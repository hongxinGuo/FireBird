/////////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Note Alpaca日线目前一次能够提供1000个数据。当日线总量超过1000个时，服务器分次提供。
/// 对于每个股票查询数据量较少（<100）的情况，可以一次申请多个股票，以减少总查询时间。
///
/////////////////////////////////////////////////////////////////////////////////////////////////////////
#pragma once

#include <cpr/response.h>

#include "AlpacaStock.h"
#include "ProductAlpaca.h"
#include "TiingoCandleLine.h"

class CDayLine;

using std::vector;
using std::unordered_map;

class CProductAlpacaStockSymbol final : public CProductAlpaca {
	struct StockSymbol {
		string symbol;
		shared_ptr<vector<CTiingoCandleLine>> pvDayLine;
	};

public:
	CProductAlpacaStockSymbol();
	// 不允许复制和赋值。
	CProductAlpacaStockSymbol(const CProductAlpacaStockSymbol&) = delete;
	CProductAlpacaStockSymbol& operator=(const CProductAlpacaStockSymbol&) = delete;
	CProductAlpacaStockSymbol(const CProductAlpacaStockSymbol&&) noexcept = delete;
	CProductAlpacaStockSymbol& operator=(const CProductAlpacaStockSymbol&&) noexcept = delete;
	~CProductAlpacaStockSymbol() override = default;

	void InquireData(std::stop_token st) override;
	cpr::Parameters CreateParameters() override { return cpr::Parameters{ { "status", "active" } }; }
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	static shared_ptr<vector<CAlpacaStockPtr>> Parse(const string& text);
};
