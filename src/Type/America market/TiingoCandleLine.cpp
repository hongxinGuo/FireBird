#include "pch.h"

#include "TiingoCandleLine.h"

#include "SystemConfiguration.h"

CTiingoCandleLine::CTiingoCandleLine() {
	m_ratio = gl_systemConfiguration.GetTiingoStockDayLineRatio();
}
