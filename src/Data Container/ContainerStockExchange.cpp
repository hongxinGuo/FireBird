////////////////////////////////////////////////////////////////////////////////////////////////
//
// 此数据使用stock_market数据库中的finnhub_stock_exchange表，
// 该表的数据来源为:
//
// 无需实时动态更新。
//
///////////////////////////////////////////////////////////////////////////////////////////////
#include "pch.h"
#include "ContainerStockExchange.h"
#include <sqlpp23/sqlpp23.h>

#include "dataBaseConnector.h"
#include "log.h"
#include "StockExchange.h"
#include "StockMarketSQLTable.h"

using namespace std;

////////////////////////////////////////////////////////////////////////////////////////////////////
///
/// Note: 此数据使用stock_market数据库中的finnhub_stock_exchange表，且必须第一个装载，以初始化sqlpp的连接池。
///
/// 由于存在全局变量，故而数据库必须在第一个使用sqlpp的类中初始化连接池。否则，sqlpp的连接池将无法正常工作。
///
////////////////////////////////////////////////////////////////////////////////////////////////////
CContainerStockExchange::CContainerStockExchange() {
	ABSL_DCHECK(gl_bDatabaseInitialized);
	LoadDB(); // 生成时即装载数据库。此数据库不更新，只装载一次，故而在生成时即执行装载数据库的操作。
}

void CContainerStockExchange::Reset() {
	m_vStockExchange.clear();
	m_mapStockExchange.clear();
}

void CContainerStockExchange::Reserve(size_t size) {
	m_vStockExchange.reserve(size);
	m_vStockExchange.clear();
	m_mapStockExchange.reserve(size);
	m_mapStockExchange.clear();
}

CStockExchangePtr CContainerStockExchange::GetItem(const string& strExchangeSymbol) const {
	if (m_mapStockExchange.contains(strExchangeSymbol)) {
		for (auto pExchange : m_vStockExchange) {
			if (strExchangeSymbol == pExchange->GetExchangeCode()) {
				return pExchange;
			}
		}
		return nullptr;
	}
	ABSL_DCHECK(false);
	return nullptr;
}

string CContainerStockExchange::GetItemExchangeCode(const size_t lIndex) const {
	return m_vStockExchange.at(lIndex)->GetExchangeCode();
}

bool CContainerStockExchange::LoadDB() {
	if (m_vStockExchange.empty()) {
		// 交易所信息永远使用工作数据库。
		try {
			using namespace StockMarket;
			const auto& t = FinnhubStockExchange{};
			auto db = gl_dbStockMarket.get();
			auto tx = sqlpp::start_transaction(db);

			auto result = db(select(all_of(t)).from(t).order_by(t.code.asc()));
			auto rows = result.size();
			Reserve(rows);

			for (const auto& row : result) {
				CStockExchangePtr pExchange;
				pExchange = make_shared<CStockExchange>();
				pExchange->SetExchangeCode(string{ row.code });
				pExchange->m_strName = string{ row.name };
				pExchange->m_strMic = string{ row.mic };
				pExchange->m_strTimeZone = string{ row.timezone };
				pExchange->m_strPreMarket = string{ row.preMarket };
				pExchange->m_strHour = string{ row.hour };
				pExchange->m_strPostMarket = string{ row.postMarket };
				pExchange->m_strCloseDate = string{ row.closeDate };
				pExchange->m_strCountry = string{ row.country };
				pExchange->m_strCountryName = string{ row.countryName };
				pExchange->m_strSource = string{ row.source };

				int openHour, openMinute, endHour, endMinute;
				sscanf_s(pExchange->m_strHour.c_str(), "%2d:%2d-%2d:%2d", &openHour, &openMinute, &endHour, &endMinute);
				pExchange->m_marketOpenTime = chrono::local_seconds(chrono::hours(openHour) + chrono::minutes(openMinute));
				pExchange->m_marketCloseTime = chrono::local_seconds(chrono::hours(endHour) + chrono::minutes(endMinute));
				m_vStockExchange.push_back(pExchange);
				m_mapStockExchange[pExchange->GetExchangeCode()] = m_vStockExchange.size();
			}
			tx.commit();
		} catch (sqlpp::mysql::exception& e) {
			logErrorDatabaseException(typeid(*this).name(), "Load profile DB", e);
			return false;
		}
	}
	return true;
}
