#pragma once

#include "FinnhubCrypto.h"
#include "ProductFinnhub.h"

class CFinnhubCrypto;

class CProductFinnhubCryptoSymbol final : public CProductFinnhub {
public:
	CProductFinnhubCryptoSymbol();

	~CProductFinnhubCryptoSymbol() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	cpr::Parameters CreateParameters() override;
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	CFinnhubCryptosPtr Parse(const string& text);
};

using CFinnhubCryptoSymbolProductPtr = shared_ptr<CProductFinnhubCryptoSymbol>;
