#pragma once

#include "FinnhubDataSource.h"
#include "VirtualWorldMarketWebProduct.h"

using std::shared_ptr;
using std::vector;

class CProductFinnhub : public CVirtualWorldMarketWebProduct {
public:
	CProductFinnhub() = default;
	// 不允许赋值。
	CProductFinnhub(const CProductFinnhub&) = delete;
	CProductFinnhub& operator=(const CProductFinnhub&) = delete;
	CProductFinnhub(const CProductFinnhub&&) noexcept = delete;
	CProductFinnhub& operator=(const CProductFinnhub&&) noexcept = delete;
	~CProductFinnhub() override = default;

	bool CheckWebData(const string&) override;
	cpr::Header CreateHeader() override {
		return cpr::Header{
			{ "X-Finnhub-Token", gl_pFinnhubDataSource->GetToken() },
			{ "Accept", "application/json" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "User-Agent", "FireBird 0.32" }
		};
	} // finnhub使用header传递令牌

	void AddInaccessibleSymbol() override; // 检查是否允许申请此类数据（当使用免费账户时，数据源会限制使用其某些功能）

	// 测试用函数
	bool Test_checkAccessRight_(const string& text) final; // todo 不再使用，准备删除之. 目前只用于测试函数中。
};
