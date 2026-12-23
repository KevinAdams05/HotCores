/*
 * Copyright 2026, the HotCores authors.
 * SPDX-License-Identifier: MIT
 */
#ifndef SYSTEM_SAMPLER_H
#define SYSTEM_SAMPLER_H

#include <string>

#include "CoreStats.h"

// Reads the sensors and the processor counters into a CoreStats.
class SystemSampler {
public:
								SystemSampler();
								~SystemSampler();

			void				Update();
			void				ResetRange() { fStats.ResetRange(); }

			const CoreStats&	Stats() const { return fStats; }
			// 0 when the sensor does not report one
			float				Critical() const { return fCritical; }

			const std::string&	Model() const { return fModel; }
			int					CountCores() const { return fCoreCount; }
			int					CountThreads() const { return fThreadCount; }
			// describes the source of the temperature for the user
			const char*			SensorName() const { return fSensorName; }

private:
								SystemSampler(const SystemSampler&);
			SystemSampler&		operator=(const SystemSampler&);

			void				_ReadTopology();
			void				_FindSensor();
	static	bool				_Read(int fd, SensorReading& reading);

			CoreStats			fStats;
			std::string			fModel;
			int					fCoreCount;
			int					fThreadCount;
			int					fSensor;
			const char*			fSensorName;
			float				fCritical;
};

#endif
