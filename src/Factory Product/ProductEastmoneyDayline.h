/////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Note 腾讯日线目前一次能够提供2000个数据。当日线总量超过2000个时，需要分次查询不同日期的数据方可。
/// 目前采用的方法是生成一次多个查询，DataSource查询后将数据暂存于本Product中，待所有查询都完成后由本Product负责将数据组合起来。
///
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <cpr/session.h>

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

	void InquireData(std::stop_token st) override;
	void InquireData2(std::stop_token st); //Note: 这个使用Session版本，测试中。
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	cpr::Header CreateHeader() override {
		return cpr::Header{
			{ "Host", "push2his.eastmoney.com" },
			{ "Referer", "https://quote.eastmoney.com" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/120.0.0.0 Safari/537.36" },
			{ "Accept", "*.*" },
			{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "Connection", "keep_alive" }
		};
	}
	cpr::Cookies CreateCookie() {
		return cpr::Cookies{
			{ "qgqp_b_id", "0a8f9e1d2c3b4a5e6f7a8b9c0d1e2f3a" },
			{ "st_asi", "delete" },
			{ "st_pvi", "99492019384729" },
			{ "st_inapp", "0" }
		};
	}
	cpr::Parameters CreateParameters() override;

	shared_ptr<vector<string>> CreateMessage() override;
	CDayLinesPtr Parse(const string& svData, const string& strStockCode);

protected:
	static cpr::Session session;
};
