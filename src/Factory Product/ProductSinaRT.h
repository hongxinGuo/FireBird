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
			{ "Referer", "https://finance.sina.com.cn" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36" },
			{ "Sec-CH-UA", R"("Google Chrome";v="131", "Chromium";v="131", "Not_A Brand";v="24")" },
			{ "Sec-CH-UA-Mobile", "?0" },
			{ "Sec-CH-UA-Platform", R"("Windows")" },
			{ "Sec-Fetch-Dest", "empty" },
			{ "Sec-Fetch-Mode", "cors" },
			{ "Sec-Fetch-Site", "same-site" },
			{ "Accept", "*/*" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "Accept-Language", "zh-CN,zh;q=0.9,en;q=0.8" },
			{ "Connection", "keep_alive" }
		};
	} // finnhub使用header传递令牌
	void WebStatusCheck(cpr::Response& r) override;
	bool CheckWebData(const string& text) override;

	void UpdateSystemStatus() override;
};
