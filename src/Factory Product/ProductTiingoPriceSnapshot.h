#pragma once

#include "ProductTiingo.h"

using std::string;
using std::chrono::local_days;
using std::vector;
using std::shared_ptr;

// 用于接收解析结果的轻量结构体
struct DailyBar {
	std::string ticker;
	local_days date;
	double close{ 0.0 };
	double open{ 0.0 };
	double high{ 0.0 };
	double low{ 0.0 };
	int64_t volume{ 0 };
	double dividend{ 0.0 };
	double splitFactor{ 1.0 };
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

	std::shared_ptr<std::vector<DailyBar>> Parse(const string& text);
	int UpdateTiingoDayLine(std::shared_ptr<std::vector<DailyBar>> pDayLines);

private:
};

using CProductTiingoPriceSnapshotPtr = shared_ptr<CProductTiingoPriceSnapshot>;
