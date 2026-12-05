#pragma once

#include "VirtualChinaMarketWebProduct.h"

class CProductTengxunRT final : public CVirtualChinaMarketWebProduct {
public:
	CProductTengxunRT();
	// 不允许赋值。
	CProductTengxunRT(const CProductTengxunRT&) = delete;
	CProductTengxunRT& operator=(const CProductTengxunRT&) = delete;
	CProductTengxunRT(const CProductTengxunRT&&) noexcept = delete;
	CProductTengxunRT& operator=(const CProductTengxunRT&&) noexcept = delete;
	~CProductTengxunRT() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	cpr::Header CreateHeader() override {
		return cpr::Header{
			{ "Referer", "https://gu.qq.com" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/120.0.0.0 Safari/537.36" },
			{ "Accept", "*.*" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "Accept-Language", "zh-CN,zh;q=0.9" }
		};
	}
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	shared_ptr<vector<string>> CreateMessage() override;

protected:
	long m_lCurrentStockPosition; // 股票当前查询位置
};
