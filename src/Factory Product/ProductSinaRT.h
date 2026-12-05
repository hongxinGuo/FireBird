#pragma once

#include "VirtualChinaMarketWebProduct.h"

using std::string;

class CProductSinaRT final : public CVirtualChinaMarketWebProduct {
public:
	CProductSinaRT();
	// 不允许复制和赋值。
	CProductSinaRT(const CProductSinaRT&) = delete;
	CProductSinaRT& operator=(const CProductSinaRT&) = delete;
	CProductSinaRT(const CProductSinaRT&&) noexcept = delete;
	CProductSinaRT& operator=(const CProductSinaRT&&) noexcept = delete;
	~CProductSinaRT() override = default;

	void InquireData(std::stop_token st) override; // default do nothing
	cpr::Header CreateHeader() override {
		return cpr::Header{
			{ "Host", "hq.sina.com.cn" },
			{ "Referer", "https://finance.sina.com.cn" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/120.0.0.0 Safari/537.36" },
			{ "Accept", "*.*" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "Accept-Language", "zh-CN,zh;q=0.9" }
		};
	} // finnhub使用header传递令牌
	void WebStatusCheck(cpr::Response& r) override;
	void UpdateSystemStatus() override;

	shared_ptr<vector<string>> CreateMessage() override;

protected:
	long m_lCurrentStockPosition; // 股票当前查询位置
};
