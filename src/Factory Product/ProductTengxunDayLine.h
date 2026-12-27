/////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Note 腾讯日线目前一次能够提供2000个数据。当日线总量超过2000个时，需要分次查询不同日期的数据方可。
/// 目前采用的方法是生成一次多个查询，DataSource查询后将数据暂存于本Product中，待所有查询都完成后由本Product负责将数据组合起来。
///
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma once

#include "VirtualChinaMarketWebProduct.h"

class CDayLine;

using std::vector;

class CProductTengxunDayLine final : public CVirtualChinaMarketWebProduct {
public:
	CProductTengxunDayLine();
	// 不允许复制和赋值。
	CProductTengxunDayLine(const CProductTengxunDayLine&) = delete;
	CProductTengxunDayLine& operator=(const CProductTengxunDayLine&) = delete;
	CProductTengxunDayLine(const CProductTengxunDayLine&&) noexcept = delete;
	CProductTengxunDayLine& operator=(const CProductTengxunDayLine&&) noexcept = delete;
	~CProductTengxunDayLine() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	cpr::Header CreateHeader() override {
		return cpr::Header{
			//	{ "Host", "qt.gimg.cn" }, //Note: 这个有问题
			//{ "Referer", "https://gu.qq.com" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36" },
			{ "Sec-CH-UA", R"("Google Chrome";v="131", "Chromium";v="131", "Not_A Brand";v="24")" },
			{ "Sec-CH-UA-Mobile", "?0" },
			{ "Sec-CH-UA-Platform", R"("Windows")" },
			{ "Sec-Fetch-Dest", "empty" },
			{ "Sec-Fetch-Mode", "cors" },
			{ "Sec-Fetch-Site", "same-site" },
			{ "Accept", "*/*" },
			{ "Cache-Control", "no-cache" },
			{ "Accept-Encoding", "gzip, deflate" },
			//{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
			{ "Connection", "keep_alive" }
		};
	}
	shared_ptr<vector<string>> CreateMessage() override;

	void SetStockIndex(long index) noexcept { m_lCurrentStockPosition = index; }

	void SetInquiryNumber(const int iNumber) { m_iInquiryNumber = iNumber; }
	int GetInquiryNumber() const { return m_iInquiryNumber; }

	void CheckAndPrepareDayLine(vector<CDayLine>& vDayLine);

protected:
	long m_lCurrentStockPosition; // 股票当前查询位置
	int m_iInquiryNumber; // 本轮查询次数
};
