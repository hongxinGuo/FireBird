#include "pch.h"

#include <sqlpp23/sqlpp23.h>

#include "dataBaseConnector.h"
#include "StockMarketSQLTable.h"
#include "TiingoStock.h"
#include "TiingoCandleLine.h"

#include "TimeConvert.h"
#include "log.h"
#include "SystemMessage.h"

using std::make_shared;

namespace ContainerTiingoStockDayLine {
	CTiingoStock s_stock;
}

CContainerTiingoStockDayLine::CContainerTiingoStockDayLine() {
	m_ratio = ContainerTiingoStockDayLine::s_stock.GetRatio();
}

void CContainerTiingoStockDayLine::SaveDB(const string& strSymbol) {
	ABSL_DCHECK(!IsSplitAdjusted()); // 拆分调整后的数据不允许更新到数据库中，因为拆分调整后的数据可能会改变原始数据的价格和成交量，导致数据库中的数据不一致。
	auto ratio = GetRatio();
	const auto start = std::chrono::steady_clock::now();

	try {
		using namespace StockMarket;
		const auto& t = TiingoStockDayline{};
		auto db = gl_dbStockMarket.get();
		auto tx = start_transaction(db);
		auto multi_insert = insert_into(t).columns(t.Date, t.Exchange, t.Symbol,
		                                           t.LastClose, t.Open, t.High, t.Low, t.Close, t.Dividend, t.SplitFactor,
		                                           t.Volume, t.Amount, t.UpAndDown, t.UpDownRate, t.ChangeHandRate, t.TotalValue, t.CurrentValue);

		// helper to insert one CTiingoCandleLine into DB via sqlpp11
		auto insertCandle = [&](const CTiingoCandleLine* pC) {
			multi_insert.add_values(
				t.Date = toFormattedDate(pC->GetDate()),
				t.Exchange = pC->GetExchange(),
				t.Symbol = pC->GetStockSymbol(),
				t.LastClose = static_cast<double>(pC->GetLastClose()) / ratio,
				t.Open = static_cast<double>(pC->GetOpen()) / ratio,
				t.High = static_cast<double>(pC->GetHigh()) / ratio,
				t.Low = static_cast<double>(pC->GetLow()) / ratio,
				t.Close = static_cast<double>(pC->GetClose()) / ratio,
				t.Dividend = pC->GetDividend(),
				t.SplitFactor = pC->GetSplitFactor(),
				t.Volume = static_cast<double>(pC->GetVolume()),
				t.Amount = static_cast<double>(pC->GetAmount()),
				t.UpAndDown = pC->GetUpDown(), // note: field name in DB was UpAndDown in original; match whatever sqlpp table defines
				t.UpDownRate = pC->GetUpDownRate(),
				t.ChangeHandRate = pC->GetChangeHandRate(),
				t.TotalValue = static_cast<double>(pC->GetTotalValue()),
				t.CurrentValue = static_cast<double>(pC->GetCurrentValue())
			);
		};

		auto lSize = Size();
		for (size_t i = 0; i < lSize; ++i) {
			const CTiingoCandleLine* pHistoryCandle = GetData(i);
			insertCandle(pHistoryCandle);
		}
		if (lSize > 0) db(multi_insert);
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "Save Day Line DB", e);
	}
	const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	gl_systemMessage.PushInnerSystemInformationMessage(
		std::format("Tiingo SaveDayLine execution time: {}ms", elapsed));
}

void CContainerTiingoStockDayLine::LoadDB(const string& strStockSymbol) {
	const auto start = std::chrono::steady_clock::now();
	Unload(); // 卸载之前的日线

	try {
		using namespace StockMarket;
		const auto& t = TiingoStockDayline{};
		auto db = gl_dbStockMarket.get();
		auto tx = start_transaction(db);
		auto result = db(select(all_of(t)).from(t).where(t.Symbol == strStockSymbol).order_by(t.Date.asc()));
		Reserve(result.size() + 2);
		for (const auto& row : result) {
			CTiingoCandleLine candle;
			auto ratio = GetRatio();

			candle.SetDate(row.Date);
			candle.SetExchange(row.Exchange);
			candle.SetStockSymbol(row.Symbol);
			candle.SetLastClose(row.LastClose * ratio);
			candle.SetOpen(row.Open * ratio);
			candle.SetHigh(row.High * ratio);
			candle.SetLow(row.Low * ratio);
			candle.SetClose(row.Close * ratio);
			candle.SetSplitFactor(row.SplitFactor);
			candle.SetDividend(row.Dividend);
			candle.SetUpDown(row.UpAndDown);
			candle.SetVolume(row.Volume);
			candle.SetAmount(row.Amount);
			candle.SetUpDownRate(row.UpDownRate);
			candle.SetChangeHandRate(row.ChangeHandRate);
			candle.SetTotalValue(row.TotalValue);
			candle.SetCurrentValue(row.CurrentValue);
			Add(candle);
		}
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "Load Day Line DB", e);
	}
	m_fDataLoaded = true;
	const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	gl_systemMessage.PushInnerSystemInformationMessage(
		std::format("ContainerTiingo LoadDB execution time: {}ms", elapsed));
}

void CContainerTiingoStockDayLine::DeleteDuplicatedDayLine(const string& strStockSymbol) const noexcept {
	if (m_vHistoryData.empty()) return;

	try {
		using namespace StockMarket;
		const auto& t = TiingoStockDayline{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);

		db(sqlpp::delete_from(t).where(t.Symbol == strStockSymbol && t.Date >= toFormattedDate(m_vHistoryData.at(0).GetDate())));
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		logErrorDatabaseException(typeid(*this).name(), "Delete Duplicated Day Line DB", e);
	}
}

void CContainerTiingoStockDayLine::UpdateDB(const string& strStockSymbol) {
	//	ABSL_DCHECK(!IsSplitAdjusted()); // 拆分调整后的数据不允许更新到数据库中，因为拆分调整后的数据可能会改变原始数据的价格和成交量，导致数据库中的数据不一致。
	auto ratio = GetRatio();
	const auto start = std::chrono::steady_clock::now();

	try {
		using namespace StockMarket;
		const auto& t = TiingoStockDayline{};
		auto db = gl_dbStockMarket.get();
		auto tx = start_transaction(db);
		auto multi_insert = insert_into(t).columns(t.Date, t.Exchange, t.Symbol,
		                                           t.LastClose, t.Open, t.High, t.Low, t.Close, t.Dividend, t.SplitFactor,
		                                           t.Volume, t.Amount, t.UpAndDown, t.UpDownRate, t.ChangeHandRate, t.TotalValue, t.CurrentValue);

		// helper to insert one CTiingoCandleLine into DB via sqlpp11
		auto insertCandle = [&](const CTiingoCandleLine* pC) {
			multi_insert.add_values(
				t.Date = toFormattedDate(pC->GetDate()),
				t.Exchange = pC->GetExchange(),
				t.Symbol = pC->GetStockSymbol(),
				t.LastClose = static_cast<double>(pC->GetLastClose()) / ratio,
				t.Open = static_cast<double>(pC->GetOpen()) / ratio,
				t.High = static_cast<double>(pC->GetHigh()) / ratio,
				t.Low = static_cast<double>(pC->GetLow()) / ratio,
				t.Close = static_cast<double>(pC->GetClose()) / ratio,
				t.Dividend = pC->GetDividend(),
				t.SplitFactor = pC->GetSplitFactor(),
				t.Volume = static_cast<double>(pC->GetVolume()),
				t.Amount = static_cast<double>(pC->GetAmount()),
				t.UpAndDown = pC->GetUpDown(), // note: field name in DB was UpAndDown in original; match whatever sqlpp table defines
				t.UpDownRate = pC->GetUpDownRate(),
				t.ChangeHandRate = pC->GetChangeHandRate(),
				t.TotalValue = static_cast<double>(pC->GetTotalValue()),
				t.CurrentValue = static_cast<double>(pC->GetCurrentValue())
			);
		};

		auto lSize = Size();
		if (Size() > 0) {
			db(sqlpp::delete_from(t).where(t.Symbol == strStockSymbol && t.Date >= toFormattedDate(GetData(0)->GetDate())));
		}

		for (size_t i = 0; i < lSize; ++i) {
			const CTiingoCandleLine* pHistoryCandle = GetData(i);
			insertCandle(pHistoryCandle);
		}
		if (lSize > 0) db(multi_insert);
		tx.commit();
	} catch (sqlpp::mysql::exception& e) {
		string msg = "Update Day Line DB for " + strStockSymbol + " failed: ";
		logErrorDatabaseException(typeid(*this).name(), msg, e);
	}
	const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	gl_systemMessage.PushInnerSystemInformationMessage(
		std::format("ContainerTiingoDayLine UpdateDB execution time: {}ms", elapsed));
}

void CContainerTiingoStockDayLine::UpdateData(const CTiingoCandleLinesPtr& pvTempDayLine) {
	Reserve(pvTempDayLine->size());
	// 将日线数据以时间为正序存入
	for (auto& dayLine : *pvTempDayLine) {
		if (dayLine.IsActive()) {
			// 清除掉不再交易（停牌或退市后出现的）的股票日线
			Add(dayLine);
		}
	}
	m_fDataLoaded = true;
}

void CContainerTiingoStockDayLine::AddLastClose() {
	if (m_vHistoryData.empty()) return;
	auto lastClose = m_vHistoryData.at(0).GetLastClose();
	for (size_t i = 1; i < m_vHistoryData.size(); ++i) {
		if (m_vHistoryData.at(i).GetLastClose() == 0) {
			m_vHistoryData.at(i).SetLastClose(lastClose);
		}
		lastClose = m_vHistoryData.at(i).GetLastClose();
	}
}

struct CSplitFactor {
	local_days date;
	double factor;
};

void CContainerTiingoStockDayLine::SplitAdjust() {
	ABSL_DCHECK(IsDataLoaded());

	SetSplitAdjusted(true);
	// 按拆分因子调整日线数据
	vector<shared_ptr<CSplitFactor>> vpSplitFactor;
	double dTotalFactor = 1.0;
	// 找出所有的拆分因子，并计算累计拆分因子。注意，拆分因子是从后向前计算的。
	for (int i = m_vHistoryData.size() - 1; i >= 0; i--) {
		auto data = m_vHistoryData.at(i);
		if (std::abs(data.GetSplitFactor() - 1.0) > EPSILON) {
			dTotalFactor *= data.GetSplitFactor();
			auto p = make_shared<CSplitFactor>();
			p->date = data.GetDate();
			p->factor = dTotalFactor;
			vpSplitFactor.push_back(p);
		}
	}
	if (vpSplitFactor.empty()) return; // 没有拆分因子，直接返回

	// 从后向前调整日线数据
	long j = 0;
	local_days prevDate;
	int i = m_vHistoryData.size() - 1;
	double currentFactor = 1.0;
	auto currentData = GetData(i);
	auto currentSpiltDate = vpSplitFactor.at(j)->date;
	while (currentData->GetDate() > currentSpiltDate) currentData = GetData(--i); // 找到拆分日的日线数据
	do {
		const double prevFactor = currentFactor;
		currentSpiltDate = vpSplitFactor.at(j)->date;
		currentFactor = vpSplitFactor.at(j)->factor;
		if (j < vpSplitFactor.size() - 1) prevDate = vpSplitFactor.at(j + 1)->date;
		else prevDate = local_days{ days(0) };

		ABSL_DCHECK(currentData->GetDate() == currentSpiltDate);
		currentData->SetLastClose(currentData->GetLastClose() * prevFactor / currentFactor); // 拆分日只有前收盘价需要调整，其他价格不调整。

		while (currentData->GetDate() > prevDate && i > 0) { // 调整拆分日之前的日线数据，直到下一个拆分日（如果有的话）
			currentData = GetData(--i);
			currentData->AdjustByFactor(currentFactor);
		}
		j++;
	} while (i > 0);
}

CTiingoCandleLine* CContainerTiingoStockDayLine::GetData(size_t lIndex) {
	return static_cast<CTiingoCandleLine*>(CVirtualDataHistoryCandle::GetData(lIndex));
}

CTiingoCandleLine* CContainerTiingoStockDayLine::GetDayLine(local_days date) {
	return static_cast<CTiingoCandleLine*>(CVirtualDataHistoryCandle::GetCandle(date));
}

void CContainerTiingoStockDayLine::Add(CTiingoCandleLine& data) {
	data.SetRatio(m_ratio);
	m_vHistoryData.push_back(data);
}
