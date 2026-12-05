#pragma once

#include "VirtualDataSource.h"
#include <cpr/cprtypes.h>

class CSinaRTDataSource : public CVirtualDataSource {
public:
	CSinaRTDataSource();
	CSinaRTDataSource(const CSinaRTDataSource& other) = delete;
	CSinaRTDataSource(CSinaRTDataSource&& other) noexcept = delete;
	CSinaRTDataSource& operator=(const CSinaRTDataSource& other) = delete;
	CSinaRTDataSource& operator=(CSinaRTDataSource&& other) noexcept = delete;
	~CSinaRTDataSource() override = default;

	bool Reset() override;

	bool GenerateInquiryMessage(const local_seconds& currentTime) override;

	void CheckWebData(const string& text) override;

	cpr::Header GetHeader() const noexcept {
		return cpr::Header{
			{ "Host", "hq.sina.com.cn" },
			{ "Referer", "https://finance.sina.com.cn" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/120.0.0.0 Safari/537.36" },
			{ "Accept", "*.*" },
			{ "Accept-Encoding", "gzip, deflate" },
			{ "Accept-Language", "zh-CN,zh;q=0.9" }
		};
	}
};

using CSinaRTDataSourcePtr = shared_ptr<CSinaRTDataSource>;
inline CSinaRTDataSourcePtr gl_pSinaRTDataSource = nullptr; // 新浪实时数据引擎，唯一实例
