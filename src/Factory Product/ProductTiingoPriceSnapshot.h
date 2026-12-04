#pragma once

#include "ProductTiingo.h"

using std::string;
using std::chrono::local_days;
using std::vector;
using std::shared_ptr;

constexpr int needMoreDayLineData_{ 5 }; // 申请日线数据时，总是多申请至少一天的数据，以便使用前日收盘价作为昨收。

// 用于接收解析结果的轻量结构体
struct DailyBar {
	std::string ticker;
	std::string date;
	double close{ 0.0 };
	double open{ 0.0 };
	double high{ 0.0 };
	double low{ 0.0 };
	int64_t volume{ 0 };
};

class CProductTiingoPriceSnapshot final : public CProductTiingo {
public:
	CProductTiingoPriceSnapshot();
	// 不允许赋值。
	CProductTiingoPriceSnapshot(const CProductTiingoPriceSnapshot&) = delete;
	CProductTiingoPriceSnapshot& operator=(const CProductTiingoPriceSnapshot&) = delete;
	CProductTiingoPriceSnapshot(const CProductTiingoPriceSnapshot&&) noexcept = delete;
	CProductTiingoPriceSnapshot& operator=(const CProductTiingoPriceSnapshot&&) noexcept = delete;
	~CProductTiingoPriceSnapshot() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	shared_ptr<vector<string>> CreateMessage() override;
	std::vector<DailyBar> Parse(const string& text);

	string GetDayLineInquiryParam(const string& strSymbol, local_days lStartDate, local_days lCurrentDate);

private:
};

using CTiingoStockDayLinePtr = shared_ptr<CProductTiingoPriceSnapshot>;
