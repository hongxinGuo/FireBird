#pragma once

#include <cpr/cprtypes.h>

#include "VirtualDataSource.h"

class CEastmoneyDayLineDataSource : public CVirtualDataSource {
public:
	CEastmoneyDayLineDataSource();
	// 只能有一个实例,不允许赋值、拷贝
	CEastmoneyDayLineDataSource(const CEastmoneyDayLineDataSource&) = delete;
	CEastmoneyDayLineDataSource& operator=(const CEastmoneyDayLineDataSource&) = delete;
	CEastmoneyDayLineDataSource(const CEastmoneyDayLineDataSource&&) noexcept = delete;
	CEastmoneyDayLineDataSource& operator=(const CEastmoneyDayLineDataSource&&) noexcept = delete;
	~CEastmoneyDayLineDataSource() override = default;
	bool Reset() override;

	bool GenerateInquiryMessage(const local_seconds& currentTime) override;

	void CheckWebData(const string& text) override;

	bool GenerateDayLine();

	bool IsUpdateDayLine() const noexcept { return m_fUpdateDayLine; }
	void SetUpdateDayLine(bool fFlag) noexcept { m_fUpdateDayLine = fFlag; }

	void SetDownLoadingStockCode(const string& strStockCode);
	string GetDownLoadingStockCode() { return m_strDownLoadingStockCode; }
	void ResetDownLoadingStockCode() { m_strDownLoadingStockCode = ""; }

	void SetInquiryTime(int iTime) noexcept { m_InquiringTime = iTime; }
	int GetInquiryTime() const noexcept { return m_InquiringTime; }

	cpr::Header GetHeader(int index) {
		return cpr::Header{
			{ "Referer", "https://quote.eastmoney.com" },
			{ "User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 Chrome/120.0.0.0 Safari/537.36" },
			{ "Accept", "*.*" },
			{ "Accept-Encoding", "gzip, deflate" }
		};
	}

protected:
	bool m_fUpdateDayLine{ true }; // 每日更新公司日线数据
	string m_strDownLoadingStockCode{};

	time_point<steady_clock> m_PrevInquireTimePoint{};
	int m_InquiringTime{ 10000 }; // 每次查询间隔，单位ms。Note:低于ms时会导致eastMoney服务器拒绝服务。目前每次10秒可以申请到数据。
};

using CEastmoneyDayLineDataSourcePtr = shared_ptr<CEastmoneyDayLineDataSource>;
inline CEastmoneyDayLineDataSourcePtr gl_pEastmoneyDayLineDataSource = nullptr;
