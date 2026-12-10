#pragma once

#include "VirtualDataSource.h"

class CTiingoFactory;

using std::unique_ptr;

class CTiingoDataSource : public CVirtualDataSource {
public:
	CTiingoDataSource();
	// 只能有一个实例,不允许赋值、拷贝
	CTiingoDataSource(const CTiingoDataSource&) = delete;
	CTiingoDataSource& operator=(const CTiingoDataSource&) = delete;
	CTiingoDataSource(const CTiingoDataSource&&) noexcept = delete;
	CTiingoDataSource& operator=(const CTiingoDataSource&&) noexcept = delete;
	~CTiingoDataSource() override = default;

	bool Reset() override;

	void CheckWebData(const string& text) override;

	bool GenerateInquiryMessage(const local_seconds& currentTime) override;

	// Tiingo.com可供申请的项目，目前共7项。
	virtual bool GenerateMarketNews();
	virtual bool GenerateSupportedTickers();
	virtual bool GenerateFundamentalDefinition();
	virtual bool GenerateCompanySymbol();
	virtual bool GenerateCryptoSymbol();
	virtual bool GenerateIEXTopOfBook();
	virtual bool GenerateStockDailyMeta();
	virtual bool GenerateStockDailyMetaFreeAccount();
	virtual bool GenerateStockDailyMetaPaidAccount();
	virtual bool GeneratePriceSnapshot();
	virtual bool GenerateChosenStockDayLine();
	virtual bool GenerateDayLine();
	virtual bool GenerateFinancialState();

	bool IsUpdateMarketNews() const noexcept { return m_fUpdateMarketNews; }
	void SetUpdateMarketNews(bool fFlag) noexcept { m_fUpdateMarketNews = fFlag; }
	bool IsUpdateSupportedTickers() const noexcept { return m_fUpdateSupportedTickers; }
	void SetUpdateSupportedTickers(bool fFlag) noexcept { m_fUpdateSupportedTickers = fFlag; }
	bool IsUpdateFundamentalDefinition() const noexcept { return m_fUpdateFundamentalDefinitions; }
	void SetUpdateFundamentalDefinition(bool fFlag) noexcept { m_fUpdateFundamentalDefinitions = fFlag; }
	bool IsUpdateStockSymbol() const noexcept { return m_fUpdateStockSymbol; }
	void SetUpdateStockSymbol(bool fFlag) noexcept { m_fUpdateStockSymbol = fFlag; }
	bool IsUpdateCryptoSymbol() const noexcept { return m_fUpdateCryptoSymbol; }
	void SetUpdateCryptoSymbol(bool fFlag) noexcept { m_fUpdateCryptoSymbol = fFlag; }
	bool IsUpdateStockDailyMeta() const noexcept { return m_fUpdateStockDailyMeta; }
	void SetUpdateStockDailyMeta(bool fFlag) noexcept { m_fUpdateStockDailyMeta = fFlag; }
	bool IsUpdateFinancialState() const noexcept { return m_fUpdateFinancialState; }
	void SetUpdateFinancialState(bool fFlag) noexcept { m_fUpdateFinancialState = fFlag; }
	bool IsUpdateChosenStockDayLine() const noexcept { return m_fUpdateChosenStockDayLine; }
	void SetUpdateChosenStockDayLine(bool fFlag) noexcept { m_fUpdateChosenStockDayLine = fFlag; }
	bool IsUpdatePriceSnapshot() const noexcept { return m_fUpdatePriceSnapshot; }
	void SetUpdatePriceSnapshot(bool fFlag) noexcept { m_fUpdatePriceSnapshot = fFlag; }
	bool IsUpdateDayLine() const noexcept { return m_fUpdateDayLine; }
	void SetUpdateDayLine(bool fFlag) noexcept { m_fUpdateDayLine = fFlag; }
	bool IsUpdateIEXTopOfBook() const noexcept { return m_fUpdateIEXTopOFBook; }
	void SetUpdateIEXTopOfBook(bool fFlag) noexcept { m_fUpdateIEXTopOFBook = fFlag; }
	bool IsEndMarketIEXTopOfBookUpdated() const noexcept { return m_fEndMarketIEXTopOfBookUpdated; }
	void SetEndMarketIEXTopOfBookUpdate(bool fFlag) noexcept { m_fEndMarketIEXTopOfBookUpdated = fFlag; }

	void SetBandWidth(long long llBandWidth) noexcept { m_llBandWidthLeft = llBandWidth; }
	long long GetBandWidthLeft() const noexcept { return m_llBandWidthLeft; }
	void SetBandWidthLeft(long long llLeft) noexcept { m_llBandWidthLeft = llLeft; }

protected:
	unique_ptr<CTiingoFactory> m_pTiingoFactory;

	// 每日所需更新项目。目前共七项。
	bool m_fUpdateMarketNews{ true }; // 每日更新市场新闻
	bool m_fUpdateSupportedTickers{ true }; // 每日更新支持的股票代码
	bool m_fUpdateFundamentalDefinitions{ true }; // 每日更新基本数据定义库
	bool m_fUpdateStockSymbol{ true }; // 每日更新公司代码库
	bool m_fUpdateCryptoSymbol{ true }; // 每日更新crypto代码库
	bool m_fUpdateStockDailyMeta{ false }; // 每日更新公司状态
	bool m_fUpdateChosenStockDayLine{ false }; // 每日更新公司日线数据
	bool m_fUpdatePriceSnapshot{ false }; // 每日更新股票价格快照
	bool m_fUpdateDayLine{ false }; // 每日更新公司日线数据
	bool m_fUpdateFinancialState{ true }; // 每日更新财经数据
	bool m_fUpdateIEXTopOFBook{ true }; // 定时更新IEX last top of book.
	bool m_fEndMarketIEXTopOfBookUpdated{ false }; // 最新交易日闭市IEXTopOfBook数据已更新。

	bool m_fTiingoDataInquiryFinished{ false };
	// 带宽限制
	long long m_llBandWidthLeft{ 5368709120 };
};

using CTiingoDataSourcePtr = shared_ptr<CTiingoDataSource>;

inline CTiingoDataSourcePtr gl_pTiingoDataSource = nullptr;
