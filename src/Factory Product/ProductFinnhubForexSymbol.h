#pragma once

#include "FinnhubForex.h"
#include "ProductFinnhub.h"

class CFinnhubForex;

class CProductFinnhubForexSymbol final : public CProductFinnhub {
public:
	CProductFinnhubForexSymbol();
	~CProductFinnhubForexSymbol() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	cpr::Parameters CreateParameters() override;
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	CForexSymbolsPtr Parse(const string& text);
};

using CProductFinnhubForexSymbolPtr = shared_ptr<CProductFinnhubForexSymbol>;
