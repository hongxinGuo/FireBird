#include "pch.h"

#include "MonthLine.h"
#include "SystemConfiguration.h"

CMonthLine::CMonthLine() {
	m_ratio = gl_systemConfiguration.GetChinaStockDayLineRatio();
}
