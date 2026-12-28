#include "pch.h"

#include "DayLine.h"
#include "SystemConfiguration.h"

CDayLine::CDayLine() {
	m_ratio = gl_systemConfiguration.GetChinaStockDayLineRatio();
}
