#include "pch.h"

#include "ContainerChinaStockMonthLine.h"
#include "ChinaStock.h"
#include "MonthLine.h"
#include "SystemConfiguration.h"

CContainerChinaStockMonthLine::CContainerChinaStockMonthLine() {
	m_ratio = gl_systemConfiguration.GetChinaStockDayLineRatio();
}

CMonthLine* CContainerChinaStockMonthLine::GetData(size_t lIndex) {
	return static_cast<CMonthLine*>((CVirtualDataHistoryCandle::GetData(lIndex)));
}

CMonthLine* CContainerChinaStockMonthLine::GetDayLine(local_days lDate) {
	return static_cast<CMonthLine*>(CVirtualDataHistoryCandle::GetCandle(lDate));
}

bool CContainerChinaStockMonthLine::Add(CMonthLine& data) {
	data.SetRatio(m_ratio);
	m_vHistoryData.push_back(data);
	return true;
}
