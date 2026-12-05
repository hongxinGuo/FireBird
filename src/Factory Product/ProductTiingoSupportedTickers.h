#pragma once

#include "ContainerTiingoSymbol.h"
#include "ProductTiingo.h"

#include "TiingoStock.h"

using std::shared_ptr;
using std::vector;
using std::string;

struct TickerRecord {
	std::string ticker;
	std::string exchange;
	std::string asset_type;
	std::string price_currency;
	std::string start_date;
	std::string end_date;
};

class CProductTiingoSupportedTickers final : public CProductTiingo {
public:
	CProductTiingoSupportedTickers();
	// 不允许赋值
	CProductTiingoSupportedTickers(const CProductTiingoSupportedTickers&) = delete;
	CProductTiingoSupportedTickers& operator=(const CProductTiingoSupportedTickers&) = delete;
	CProductTiingoSupportedTickers(const CProductTiingoSupportedTickers&&) noexcept = delete;
	CProductTiingoSupportedTickers& operator=(const CProductTiingoSupportedTickers&&) noexcept = delete;
	~CProductTiingoSupportedTickers() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	cpr::Header CreateHeader() override {
		return cpr::Header{
			{ "Authorization", "Token " + gl_pTiingoDataSource->GetToken() },
			{ "Content-Type", "application/json" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "User-Agent", "FireBird 0.32" }
		};
	} // Tiingo使用header传递令牌
	void CreateDelistedStock(const vector<TickerRecord>& records);
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	std::vector<TickerRecord> ParseZipFromMemory(const std::string& zip_data);
	void DeleteDuplicatedSymbol(const shared_ptr<vector<shared_ptr<CTiingoStock>>>& pvTiingoStock);
	void SaveNewSymbol();
	void SaveDelistedSymbol();

protected:
	CContainerTiingoSymbol m_containerCurrentTiingoSymbols;
};

using CProductTiingoSupportedTickersPtr = shared_ptr<CProductTiingoSupportedTickers>;
