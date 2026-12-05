/////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Note 腾讯日线目前一次能够提供2000个数据。当日线总量超过2000个时，需要分次查询不同日期的数据方可。
/// 目前采用的方法是生成一次多个查询，DataSource查询后将数据暂存于本Product中，待所有查询都完成后由本Product负责将数据组合起来。
///
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "DayLine.h"
#include "VirtualChinaMarketWebProduct.h"

using std::string_view;
class CDayLine;

using std::vector;
using std::shared_ptr;
using std::string_view;
using std::string;

class CProductEastmoneyDayLine final : public CVirtualChinaMarketWebProduct {
public:
	CProductEastmoneyDayLine();
	// 不允许复制和赋值。
	CProductEastmoneyDayLine(const CProductEastmoneyDayLine&) = delete;
	CProductEastmoneyDayLine& operator=(const CProductEastmoneyDayLine&) = delete;
	CProductEastmoneyDayLine(const CProductEastmoneyDayLine&&) noexcept = delete;
	CProductEastmoneyDayLine& operator=(const CProductEastmoneyDayLine&&) noexcept = delete;
	~CProductEastmoneyDayLine() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	cpr::Header CreateHeader() override {
		return cpr::Header{
			{ "Referer", "https://quote.eastmoney.com" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/120.0.0.0 Safari/537.36" },
			{ "Accept", "*.*" },
			{ "Accept-Encoding", "gzip, deflate" }
		};
	}

	shared_ptr<vector<string>> CreateMessage() override;
	CDayLinesPtr Parse(const string& svData, const string& strStockCode);

	void SetInquiryNumber(const int iNumber) { m_iInquiryNumber = iNumber; }
	int GetInquiryNumber() const { return m_iInquiryNumber; }

protected:
	long m_lCurrentStockPosition; // 股票当前查询位置
	int m_iInquiryNumber; // 本轮查询次数
};
