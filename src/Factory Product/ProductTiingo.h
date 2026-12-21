#pragma once

#include "TiingoDataSource.h"
#include "VirtualWorldMarketWebProduct.h"

class CProductTiingo : public CVirtualWorldMarketWebProduct {
public:
	CProductTiingo() = default;
	// 不允许赋值。
	CProductTiingo(const CProductTiingo&) = delete;
	CProductTiingo& operator=(const CProductTiingo&) = delete;
	CProductTiingo(const CProductTiingo&&) noexcept = delete;
	CProductTiingo& operator=(const CProductTiingo&&) noexcept = delete;
	~CProductTiingo() override = default;

	bool CheckWebData(const string& text) override;
	cpr::Header CreateHeader() override {
		return cpr::Header{
			{ "Authorization", "Token " + gl_pTiingoDataSource->GetToken() },
			{ "Content-Type", "application/json" },
			{ "Connection", "keep-alive" }
		};
	} // Tiingo使用header传递令牌

	void AddInaccessibleSymbol() override; // 检查是否允许申请此类数据（当使用免费账户时，数据源会限制使用其某些功能）

};
