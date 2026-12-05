#pragma once

#include "AlpacaDataSource.h"
#include "VirtualWorldMarketWebProduct.h"

class CProductAlpaca : public CVirtualWorldMarketWebProduct {
public:
	CProductAlpaca() = default;
	// 不允许赋值。
	CProductAlpaca(const CProductAlpaca&) = delete;
	CProductAlpaca& operator=(const CProductAlpaca&) = delete;
	CProductAlpaca(const CProductAlpaca&&) noexcept = delete;
	CProductAlpaca& operator=(const CProductAlpaca&&) noexcept = delete;
	~CProductAlpaca() override = default;

	cpr::Header CreateHeader() override {
		return cpr::Header{
			gl_pAlpacaDataSource->GetApiKeyPair(),
			gl_pAlpacaDataSource->GetSecretKeyPair(),
			{ "accept", "application/json" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "User-Agent", "FireBird 0.32" }
		};
	} // finnhub使用header传递令牌
};
