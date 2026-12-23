/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#include "SystemSampler.h"

#include <Drivers.h>
#include <OS.h>

#include <algorithm>
#include <dirent.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

// In order of preference. The chipset sensor (pch_thermal) is left out on
// purpose: it is not the processor's temperature.
static const struct {
	const char* directory;
	const char* name;
} kSensors[] = {
	{ "intel_cpu_thermal", "Intel digital thermal sensor" },
	{ "amd_thermal", "AMD Tctl" },
	{ "acpi_thermal", "ACPI thermal zone (may not be the CPU)" }
};


static std::string
ProcessorName()
{
#if defined(__i386__) || defined(__x86_64__)
	cpuid_info info;
	if (get_cpuid(&info, 0x80000000, 0) == B_OK
		&& info.regs.eax >= 0x80000004) {
		char name[49] = {};
		for (uint32 i = 0; i < 3; i++) {
			if (get_cpuid(&info, 0x80000002 + i, 0) != B_OK)
				break;
			const uint32 regs[4] = { info.regs.eax, info.regs.ebx,
				info.regs.ecx, info.regs.edx };
			memcpy(name + i * 16, regs, 16);
		}
		std::string result(name);
		size_t start = result.find_first_not_of(' ');
		if (start != std::string::npos) {
			return result.substr(start,
				result.find_last_not_of(' ') - start + 1);
		}
	}
#elif defined(__arm__) || defined(__aarch64__)
	uint32 count = 0;
	if (get_cpu_topology_info(NULL, &count) == B_OK && count > 0) {
		std::vector<cpu_topology_node_info> nodes(count);
		if (get_cpu_topology_info(nodes.data(), &count) == B_OK) {
			for (uint32 i = 0; i < count && i < nodes.size(); i++) {
				if (nodes[i].type != B_TOPOLOGY_CORE)
					continue;
				// the main ID register: the part number is in bits 15-4
				switch ((nodes[i].data.core.model >> 4) & 0xfff) {
					case 0xc08:
						return "Arm Cortex-A8";
					case 0xc09:
						return "Arm Cortex-A9";
				}
				return "Arm processor";
			}
		}
	}
#endif
	return "Unknown processor";
}


SystemSampler::SystemSampler()
	:
	fModel(ProcessorName()),
	fCoreCount(0),
	fThreadCount(0),
	fSensor(-1),
	fSensorName("No CPU temperature sensor found"),
	fCritical(0)
{
	_ReadTopology();
	_FindSensor();
	Update();
}


SystemSampler::~SystemSampler()
{
	if (fSensor >= 0)
		close(fSensor);
	for (int fd : fOthers)
		close(fd);
}


void
SystemSampler::Update()
{
	SensorReading reading;
	if (fSensor >= 0)
		_Read(fSensor, reading);
	if (reading.hasCritical)
		fCritical = reading.critical;

	std::vector<cpu_info> infos(fThreadCount);
	memset(infos.data(), 0, infos.size() * sizeof(cpu_info));
	std::vector<CpuSample> cpus(fThreadCount);
	const bigtime_t now = system_time();
	if (get_cpu_info(0, fThreadCount, infos.data()) == B_OK) {
		for (int i = 0; i < fThreadCount; i++) {
			cpus[i].activeTime = infos[i].active_time;
			cpus[i].frequency = infos[i].current_frequency;
		}
	}

	fStats.Update(reading, cpus, now);

	for (size_t i = 0; i < fOthers.size(); i++) {
		SensorReading other;
		_Read(fOthers[i], other);
		fStats.UpdateOther(i, other);
	}
}


void
SystemSampler::_ReadTopology()
{
	system_info system;
	fThreadCount = get_system_info(&system) == B_OK ? system.cpu_count : 1;

	std::vector<std::vector<int> > cores;
	uint32 count = 0;
	if (get_cpu_topology_info(NULL, &count) == B_OK && count > 0) {
		// The nodes come depth first, so threads follow their core.
		std::vector<cpu_topology_node_info> nodes(count);
		if (get_cpu_topology_info(nodes.data(), &count) == B_OK) {
			for (uint32 i = 0; i < count && i < nodes.size(); i++) {
				if (nodes[i].type == B_TOPOLOGY_CORE)
					cores.push_back(std::vector<int>());
				else if (nodes[i].type == B_TOPOLOGY_SMT && !cores.empty())
					cores.back().push_back(nodes[i].id);
			}
		}
	}
	if (cores.empty()) {
		for (int i = 0; i < fThreadCount; i++)
			cores.push_back(std::vector<int>(1, i));
	}

	fCoreCount = cores.size();
	fStats.SetCores(cores);
}


void
SystemSampler::_FindSensor()
{
	// The override lets the tests feed saved sensor output to the app.
	const char* root = getenv("HOTCORES_SENSOR_ROOT");
	if (root == NULL)
		root = "/dev/power";

	for (size_t i = 0; i < sizeof(kSensors) / sizeof(kSensors[0]); i++) {
		std::string path = std::string(root) + "/" + kSensors[i].directory;
		DIR* dir = opendir(path.c_str());
		if (dir == NULL)
			continue;
		std::vector<std::string> names;
		while (dirent* entry = readdir(dir)) {
			if (entry->d_name[0] != '.')
				names.push_back(entry->d_name);
		}
		closedir(dir);
		std::sort(names.begin(), names.end());

		for (size_t j = 0; j < names.size(); j++) {
			int fd = open((path + "/" + names[j]).c_str(),
				O_RDONLY | O_CLOEXEC);
			if (fd < 0)
				continue;
			SensorReading reading;
			if (_Read(fd, reading)
				&& (reading.hasCurrent || !reading.cpus.empty())) {
				fSensor = fd;
				fSensorName = kSensors[i].name;
				return;
			}
			close(fd);
		}
	}

	if (getenv("HOTCORES_SENSOR_ROOT") != NULL)
		return;

	// The Toshiba AC100 has a sensor chip for the board and the processor. It
	// names the one it reports: on some units the one of the processor does
	// not work.
	int fd = open("/dev/sensor/adt7461", O_RDONLY | O_CLOEXEC);
	if (fd < 0)
		return;
	SensorReading reading;
	char name[32] = {};
	if (!_Read(fd, reading) || !reading.hasCurrent) {
		close(fd);
	} else if (ioctl(fd, B_GET_DEVICE_NAME, name, sizeof(name)) == 0
		&& strcmp(name, "Board") == 0) {
		_AddOther("Mainboard", fd);
		fSensorName = "None for the CPU, only for the mainboard";
	} else {
		fSensor = fd;
		fSensorName = "ADT7461";
	}
}


void
SystemSampler::_AddOther(const char* name, int fd)
{
	fOthers.push_back(fd);
	fStats.AddOther(name);
}


bool
SystemSampler::_Read(int fd, SensorReading& reading)
{
	char buffer[4096];
	ssize_t length = pread(fd, buffer, sizeof(buffer), 0);
	if (length <= 0)
		return false;
	reading = ParseSensorText(std::string(buffer, length));
	return true;
}
