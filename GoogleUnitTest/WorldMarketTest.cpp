#include "pch.h"

#include <gmock/gmock-matchers.h>
#include <gmock/gmock-more-matchers.h>

#include "GeneralCheck.h"

#include "SystemMessage.h"

#include "FinnhubStock.h"
#include "FinnhubForex.h"
#include "FinnhubDataSource.h"
#include "FinnhubCrypto.h"
#include "WorldMarket.h"
#include "ContainerFinnhubStock.h"

#include <sqlpp23/sqlpp23.h>

#include "ContainerFinnhubCountry.h"
#include "ContainerFinnhubCrypto.h"
#include "ContainerFinnhubCryptoExchange.h"
#include "ContainerFinnhubEconomicCalendar.h"
#include "ContainerFinnhubForexExchange.h"
#include "containerFinnhubForexSymbol.h"
#include "ContainerTiingoStock.h"
#include "dataBaseConnector.h"
#include "EconomicCalendar.h"
#include "MarketTask.h"
#include "StockMarketSQLTable.h"
#include "SystemConfiguration.h"
#include "TiingoStock.h"
#include "TimeConvert.h"

using namespace testing;
using namespace std;

namespace FireBirdTest {
	class CWorldMarketTest : public Test {
	protected:
		static void SetUpTestSuite() {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		static void TearDownTestSuite() {
			EXPECT_THAT(gl_systemMessage.InformationSize(), 0);
			SCOPED_TRACE("");
			GeneralCheck();
		}

		void SetUp() override {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		void TearDown() override {
			// clearUp
			gl_pFinnhubDataSource->SetInquiring(false);

			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
	};

	TEST_F(CWorldMarketTest, TestIsResetSystemTime) {
		EXPECT_FALSE(gl_pWorldMarket->IsTimeToResetSystem(GetPrevTime(gl_pWorldMarket->GetResetTime(), 0h, 2min, 1s)));
		EXPECT_TRUE(gl_pWorldMarket->IsTimeToResetSystem(GetPrevTime(gl_pWorldMarket->GetResetTime(), 0h, 2min, 0s)));
		EXPECT_TRUE(gl_pWorldMarket->IsTimeToResetSystem(GetPrevTime(gl_pWorldMarket->GetResetTime(), 0h, 1min, 59s)));
		EXPECT_TRUE(gl_pWorldMarket->IsTimeToResetSystem(GetNextTime(gl_pWorldMarket->GetResetTime(), 0h, 4min, 59s)));
		EXPECT_TRUE(gl_pWorldMarket->IsTimeToResetSystem(GetNextTime(gl_pWorldMarket->GetResetTime(), 0h, 5min, 0s)));
		EXPECT_FALSE(gl_pWorldMarket->IsTimeToResetSystem(GetNextTime(gl_pWorldMarket->GetResetTime(), 0h, 5min, 1s)));
	}

	TEST_F(CWorldMarketTest, TestGetTotalStock) {
		EXPECT_EQ(gl_pDataContainerFinnhubStock->Size(), 4847) << "默认状态下数据库总数为4847(全部上海股票和小部分美国股票)";
	}

	TEST_F(CWorldMarketTest, TestIsStock) {
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsSymbol("000000.SS"));
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsSymbol("000001.SS"));
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsSymbol("600601.SS"));
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsSymbol("A"));
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsSymbol("000001.SZ")) << "目前测试数据库中只有上海和美国股票集";

		const auto pStock = make_shared<CFinnhubStock>();
		pStock->SetSymbol(string_view("000000.SS"));
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("000001.SS"));
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("600601.SS"));
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("A"));
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("000001.SZ"));
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
	}

	TEST_F(CWorldMarketTest, TestIsTiingoStock) {
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol("000000.SS"));
		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsSymbol("AA"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol("600601.SS"));
		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsSymbol("A"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol("000001.SZ")) << "目前测试数据库中只有上海和美国股票集";

		const auto pStock = make_shared<CFinnhubStock>();
		pStock->SetSymbol(string_view("000000.SS"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("AA"));
		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("600601.SS"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("A"));
		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsSymbol(pStock));
		pStock->SetSymbol(string_view("000001.SZ"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pStock));

		const auto pTiingoStock = make_shared<CTiingoStock>();
		pTiingoStock->SetSymbol(string_view("000000.SS"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pTiingoStock));
		pTiingoStock->SetSymbol(string_view("AA"));
		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsSymbol(pTiingoStock));
		pTiingoStock->SetSymbol(string_view("600601.SS"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pTiingoStock));
		pTiingoStock->SetSymbol(string_view("A"));
		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsSymbol(pTiingoStock));
		pTiingoStock->SetSymbol(string_view("000001.SZ"));
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pTiingoStock));
	}

	TEST_F(CWorldMarketTest, TestGetTiingoStock) {
		CTiingoStockPtr pStock = gl_pDataContainerTiingoStock->GetStock(0); // A
		EXPECT_EQ(pStock->GetSymbol(), "A") << "第一个股票代码为A";
		pStock = gl_pDataContainerTiingoStock->GetStock("A");
		EXPECT_FALSE(pStock == nullptr);
		EXPECT_EQ(pStock->GetName(), "Agilent Technologies Inc");
	}

	TEST_F(CWorldMarketTest, TestIsUpdateProfileDB) {
		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			const CFinnhubStockPtr pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			pStock->SetUpdateProfileDB(false);
		}
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsUpdateProfileDB());

		gl_pDataContainerFinnhubStock->GetItem(0)->SetUpdateProfileDB(true);
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsUpdateProfileDB());

		gl_pDataContainerFinnhubStock->GetItem(0)->SetUpdateProfileDB(false);
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsUpdateProfileDB());
	}

	TEST_F(CWorldMarketTest, TestAddStock) {
		const auto pStock = make_shared<CFinnhubStock>();
		pStock->SetSymbol(string_view("000001.SZ"));

		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
		gl_pDataContainerFinnhubStock->Add(pStock);
		EXPECT_TRUE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
		EXPECT_EQ(gl_pDataContainerFinnhubStock->Size(), 4848);
		gl_pDataContainerFinnhubStock->Delete(pStock);
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsSymbol(pStock));
		EXPECT_EQ(gl_pDataContainerFinnhubStock->Size(), 4847);
	}

	TEST_F(CWorldMarketTest, TestDeleteStock) {
		// do nothing. 已经在TestAddStock中测试了DeleteStock函数
		CFinnhubStockPtr pStock = nullptr;

		gl_pDataContainerFinnhubStock->Delete(pStock);

		pStock = make_shared<CFinnhubStock>();
		pStock->SetSymbol(string_view("000001.SZ"));
		gl_pDataContainerFinnhubStock->Delete(pStock); // "此股票代码不存在于代码集中";
	}

	TEST_F(CWorldMarketTest, TestGetStock) {
		CFinnhubStockPtr pStock = gl_pDataContainerFinnhubStock->GetItem(0); // 000001.SS
		EXPECT_EQ(pStock->GetSymbol(), "000001.SS") << "第一个股票代码为000001.SS";
		pStock = gl_pDataContainerFinnhubStock->GetItem("000001.SS");
		EXPECT_FALSE(pStock == nullptr);
		EXPECT_EQ(pStock->GetDescription(), "SSE Composite Index");
	}

	TEST_F(CWorldMarketTest, TestAddTiingoStock) {
		const auto pStock = make_shared<CTiingoStock>();
		const auto lTotalStock = gl_pDataContainerTiingoStock->Size();
		pStock->SetSymbol(string_view("ABCDEF"));

		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pStock));
		gl_pDataContainerTiingoStock->Add(pStock);
		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsSymbol(pStock));
		EXPECT_EQ(gl_pDataContainerTiingoStock->Size(), lTotalStock + 1);
		gl_pDataContainerTiingoStock->Delete(pStock);
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsSymbol(pStock));
		EXPECT_EQ(gl_pDataContainerTiingoStock->Size(), lTotalStock);
	}

	TEST_F(CWorldMarketTest, TestDeleteTiingoStock) {
		// do nothing. 已经在TestAddStock中测试了DeleteStock函数
		CTiingoStockPtr pStock = nullptr;

		gl_pDataContainerTiingoStock->Delete(pStock);

		pStock = make_shared<CTiingoStock>();
		pStock->SetSymbol(string_view("ABCDEF"));
		gl_pDataContainerTiingoStock->Delete(pStock);
	}

	TEST_F(CWorldMarketTest, TestIsForexExchange) {
		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->IsExchange("ABC"));
		EXPECT_TRUE(gl_pDataContainerFinnhubForexExchange->IsExchange("forex.com"));
		EXPECT_TRUE(gl_pDataContainerFinnhubForexExchange->IsExchange("ic markets"));
	}

	TEST_F(CWorldMarketTest, TestAddForexExchange) {
		const auto lTotalForexExchange = gl_pDataContainerFinnhubForexExchange->Size();
		const string strForexExchange = "000001.SZ";

		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->IsExchange(strForexExchange));
		gl_pDataContainerFinnhubForexExchange->Add(strForexExchange);
		EXPECT_TRUE(gl_pDataContainerFinnhubForexExchange->IsExchange(strForexExchange));
		EXPECT_EQ(gl_pDataContainerFinnhubForexExchange->Size(), lTotalForexExchange + 1);
		gl_pDataContainerFinnhubForexExchange->Delete(strForexExchange);
		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->IsExchange(strForexExchange));
		EXPECT_EQ(gl_pDataContainerFinnhubForexExchange->Size(), lTotalForexExchange);
	}

	TEST_F(CWorldMarketTest, TestDeleteForexExchange) {
		// do nothing. 已经在TestAddForexExchange中测试了DeleteForexExchange函数
		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->Delete("Test")) << "此符号在符号集中不存在";
	}

	TEST_F(CWorldMarketTest, TestIsForexSymbol) {
		EXPECT_FALSE(gl_pDataFinnhubForexSymbol->IsSymbol("ABC"));
		EXPECT_TRUE(gl_pDataFinnhubForexSymbol->IsSymbol("OANDA:XAU_SGD"));
		EXPECT_TRUE(gl_pDataFinnhubForexSymbol->IsSymbol("FXCM:EUR/CHF"));

		const auto pForexSymbol = make_shared<CFinnhubForex>();
		pForexSymbol->SetSymbol(string_view("ABC"));
		EXPECT_FALSE(gl_pDataFinnhubForexSymbol->IsSymbol(pForexSymbol));
		pForexSymbol->SetSymbol(string_view("OANDA:XAU_SGD"));
		EXPECT_TRUE(gl_pDataFinnhubForexSymbol->IsSymbol(pForexSymbol));
		pForexSymbol->SetSymbol(string_view("FXCM:EUR/CHF"));
		EXPECT_TRUE(gl_pDataFinnhubForexSymbol->IsSymbol(pForexSymbol));
	}

	TEST_F(CWorldMarketTest, TestAddForexSymbol) {
		const auto pForexSymbol = make_shared<CFinnhubForex>();
		const auto lTotalForexSymbol = gl_pDataFinnhubForexSymbol->Size();
		pForexSymbol->SetSymbol(string_view("000001.SZ"));

		EXPECT_FALSE(gl_pDataFinnhubForexSymbol->IsSymbol(pForexSymbol));
		gl_pDataFinnhubForexSymbol->Add(pForexSymbol);
		EXPECT_TRUE(gl_pDataFinnhubForexSymbol->IsSymbol(pForexSymbol));
		EXPECT_EQ(gl_pDataFinnhubForexSymbol->Size(), lTotalForexSymbol + 1);
		gl_pDataFinnhubForexSymbol->Delete(pForexSymbol);
		EXPECT_FALSE(gl_pDataFinnhubForexSymbol->IsSymbol(pForexSymbol));
		EXPECT_EQ(gl_pDataFinnhubForexSymbol->Size(), lTotalForexSymbol);
	}

	TEST_F(CWorldMarketTest, TestDeleteForexSymbol) {
		// do nothing. 已经在TestAddForexSymbol中测试了DeleteForexSymbol函数
		CForexSymbolPtr pForexSymbol = nullptr;

		gl_pDataFinnhubForexSymbol->Delete(pForexSymbol); // "空指针";

		pForexSymbol = make_shared<CFinnhubForex>();
		pForexSymbol->SetSymbol(string_view("000001.SZ"));
		gl_pDataFinnhubForexSymbol->Delete(pForexSymbol); // "此符号在符号集中不存在";
	}

	TEST_F(CWorldMarketTest, TestIsCryptoExchange) {
		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->IsExchange("ABC"));
		EXPECT_TRUE(gl_pDataContainerFinnhubCryptoExchange->IsExchange("BITFINEX"));
		EXPECT_TRUE(gl_pDataContainerFinnhubCryptoExchange->IsExchange("HUOBI"));
	}

	TEST_F(CWorldMarketTest, TestAddCryptoExchange) {
		const auto lTotalCryptoExchange = gl_pDataContainerFinnhubCryptoExchange->Size();
		const string strCryptoExchange = "000001.SZ";

		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->IsExchange(strCryptoExchange));
		gl_pDataContainerFinnhubCryptoExchange->Add(strCryptoExchange);
		EXPECT_TRUE(gl_pDataContainerFinnhubCryptoExchange->IsExchange(strCryptoExchange));
		EXPECT_EQ(gl_pDataContainerFinnhubCryptoExchange->Size(), lTotalCryptoExchange + 1);
		gl_pDataContainerFinnhubCryptoExchange->Delete(strCryptoExchange);
		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->IsExchange(strCryptoExchange));
		EXPECT_EQ(gl_pDataContainerFinnhubCryptoExchange->Size(), lTotalCryptoExchange);
	}

	TEST_F(CWorldMarketTest, TestDeleteCryptoExchange) {
		// do nothing. 已经在TestAddCryptoExchange中测试了DeleteCryptoExchange函数
		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->Delete("Test")) << "此符号在符号集中不存在";
	}

	TEST_F(CWorldMarketTest, TestIsCryptoSymbol) {
		EXPECT_FALSE(gl_pDataFinnhubCryptoSymbol->IsSymbol("ABC"));
		EXPECT_TRUE(gl_pDataFinnhubCryptoSymbol->IsSymbol("POLONIEX:BTC_DOT"));
		EXPECT_TRUE(gl_pDataFinnhubCryptoSymbol->IsSymbol("BINANCE:USDTUAH"));
		EXPECT_TRUE(gl_pDataFinnhubCryptoSymbol->IsSymbol("COINBASE:TRIBE-USD"));

		const auto pCryptoSymbol = make_shared<CFinnhubCrypto>();
		pCryptoSymbol->SetSymbol(string_view("ABC"));
		EXPECT_FALSE(gl_pDataFinnhubCryptoSymbol->IsSymbol(pCryptoSymbol));
		pCryptoSymbol->SetSymbol(string_view("BINANCE:USDTUAH"));
		EXPECT_TRUE(gl_pDataFinnhubCryptoSymbol->IsSymbol(pCryptoSymbol));
		pCryptoSymbol->SetSymbol(string_view("COINBASE:TRIBE-USD"));
		EXPECT_TRUE(gl_pDataFinnhubCryptoSymbol->IsSymbol(pCryptoSymbol));
	}

	TEST_F(CWorldMarketTest, TestAddCryptoSymbol) {
		const auto pCryptoSymbol = make_shared<CFinnhubCrypto>();
		const auto lTotalCryptoSymbol = gl_pDataFinnhubCryptoSymbol->Size();
		pCryptoSymbol->SetSymbol(string_view("000001.SZ"));

		EXPECT_FALSE(gl_pDataFinnhubCryptoSymbol->IsSymbol(pCryptoSymbol));
		gl_pDataFinnhubCryptoSymbol->Add(pCryptoSymbol);
		EXPECT_TRUE(gl_pDataFinnhubCryptoSymbol->IsSymbol(pCryptoSymbol));
		EXPECT_EQ(gl_pDataFinnhubCryptoSymbol->Size(), lTotalCryptoSymbol + 1);

		gl_pDataFinnhubCryptoSymbol->Delete(pCryptoSymbol);
		EXPECT_FALSE(gl_pDataFinnhubCryptoSymbol->IsSymbol(pCryptoSymbol));
		EXPECT_EQ(gl_pDataFinnhubCryptoSymbol->Size(), lTotalCryptoSymbol);
	}

	TEST_F(CWorldMarketTest, TestDeleteCryptoSymbol) {
		// do nothing. 已经在TestAddCryptoSymbol中测试了DeleteCryptoSymbol函数
		CFinnhubCryptoPtr pCryptoSymbol = nullptr;

		gl_pDataFinnhubCryptoSymbol->Delete(pCryptoSymbol); // "空指针";

		pCryptoSymbol = make_shared<CFinnhubCrypto>();
		pCryptoSymbol->SetSymbol(string_view("000001.SZ"));
		gl_pDataFinnhubCryptoSymbol->Delete(pCryptoSymbol); // "此符号在符号集中不存在";
	}

	TEST_F(CWorldMarketTest, TestIsCountry) {
		CCountry country;

		EXPECT_FALSE(gl_pDataContainerFinnhubCountry->IsCountry("ABC"));
		EXPECT_TRUE(gl_pDataContainerFinnhubCountry->IsCountry("American Samoa"));

		country.m_strCountry = "ABC";
		EXPECT_FALSE(gl_pDataContainerFinnhubCountry->IsCountry(country));
		country.m_strCountry = "American Samoa";
		EXPECT_TRUE(gl_pDataContainerFinnhubCountry->IsCountry(country));
	}

	TEST_F(CWorldMarketTest, TestAddCountry) {
		CCountry country;
		const auto lTotalCountry = gl_pDataContainerFinnhubCountry->GetTotalCountry();
		country.m_strCountry = "SZ";

		EXPECT_FALSE(gl_pDataContainerFinnhubCountry->IsCountry(country));
		gl_pDataContainerFinnhubCountry->Add(country);
		EXPECT_TRUE(gl_pDataContainerFinnhubCountry->IsCountry(country));
		EXPECT_EQ(gl_pDataContainerFinnhubCountry->GetTotalCountry(), lTotalCountry + 1);
		gl_pDataContainerFinnhubCountry->Delete(country);
		EXPECT_FALSE(gl_pDataContainerFinnhubCountry->IsCountry(country));
		EXPECT_EQ(gl_pDataContainerFinnhubCountry->GetTotalCountry(), lTotalCountry);
	}

	TEST_F(CWorldMarketTest, TestUpdateCountryDB) {
		const size_t lTotal = gl_pDataContainerFinnhubCountry->GetTotalCountry();

		CCountry country;
		country.m_strCode2 = "AB";
		country.m_strCountry = "NoName";
		EXPECT_FALSE(gl_pDataContainerFinnhubCountry->IsCountry(country));
		gl_pDataContainerFinnhubCountry->Add(country);
		EXPECT_EQ(gl_pDataContainerFinnhubCountry->GetTotalCountry(), lTotal + 1);
		gl_pDataContainerFinnhubCountry->UpdateDB(std::stop_token{}); // 此测试函数执行完后，新增了一个Country没有删除（数据库中的删除了）。

		// 恢复原状
		using namespace StockMarket;
		const auto& t = FinnhubCountryList{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);
		db(delete_from(t).where(t.Code2 == std::string("AB")));
		tx.commit();

		gl_pDataContainerFinnhubCountry->Delete(country);
	}

	TEST_F(CWorldMarketTest, TestUpdateStockProfileDB) {
		auto pStock = make_shared<CFinnhubStock>();
		pStock->SetSymbol(string_view("SS.SS.US"));
		EXPECT_FALSE(gl_pDataContainerFinnhubStock->IsSymbol(pStock)); // 确保是一个新股票代码
		pStock->SetNewStock(true);
		pStock->SetCurrency("No Currency");
		pStock->SetUpdateProfileDB(true);
		gl_pDataContainerFinnhubStock->Add(pStock);
		pStock = gl_pDataContainerFinnhubStock->GetItem("000001.SS");
		EXPECT_TRUE(pStock != nullptr);
		EXPECT_EQ(pStock->GetCurrency(), "CNY");
		pStock->SetCurrency("Currency"); // 更新这个条目
		pStock->SetUpdateProfileDB(true);

		try {
			gl_pDataContainerFinnhubStock->UpdateProfileDB(std::stop_token{});
		} catch (std::exception& e) {
			EXPECT_TRUE(false) << e.what();
		} catch (CException& e) {
			EXPECT_TRUE(false);
		} catch (...) {
			EXPECT_TRUE(false) << "未知exception";
			ASSERT_FALSE(true);
		}

		using namespace StockMarket;
		const auto& t = FinnhubStockProfile{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);

		auto result = db(select(all_of(t)).from(t).where(t.Symbol == std::string("000001.SS")));
		size_t rows = result.size();
		EXPECT_EQ(rows, 1);
		auto& row = result.front();
		string str = string{ row.Currency };
		EXPECT_STREQ(str.c_str(), "Currency") << "此条目已更新";

		db(update(t).set(t.Currency = std::string("CNY")).where(t.Symbol == std::string("000001.SS")));

		auto result2 = db(select(all_of(t)).from(t).where(t.Symbol == std::string("SS.SS.US")));
		size_t rows2 = result2.size();
		EXPECT_EQ(rows2, 1);
		auto& row2 = result2.front();
		string str2 = string{ row2.Currency };
		EXPECT_STREQ(str2.c_str(), "No Currency") << "此条目已更新";

		db(sqlpp::delete_from(t).where(t.Symbol == std::string("SS.SS.US")));
		tx.commit();

		// 恢复原状
		pStock = gl_pDataContainerFinnhubStock->GetItem("SS.SS.US");
		EXPECT_TRUE(pStock != nullptr);
		gl_pDataContainerFinnhubStock->Delete(pStock);
		pStock = gl_pDataContainerFinnhubStock->GetItem("000001.SS");
		EXPECT_TRUE(pStock != nullptr);
		pStock->SetCurrency("CNY");
		while (gl_systemMessage.InnerSystemInfoSize() > 0) gl_systemMessage.PopInnerSystemInformationMessage();
		EXPECT_EQ(gl_pDataContainerFinnhubStock->Size(), 4847);
	}

	TEST_F(CWorldMarketTest, TestUpdateDayLineDB) {
		EXPECT_TRUE(gl_pWorldMarket->UpdateFinnhubStockDayLineDB(std::stop_token{}));

		EXPECT_FALSE(gl_pDataContainerFinnhubStock->GetItem(0)->IsUpdateDayLineDB()) << "此标识被重置";
		gl_pDataContainerFinnhubStock->GetItem(0)->SetUpdateDayLineDB(true);

		EXPECT_TRUE(gl_pWorldMarket->UpdateFinnhubStockDayLineDB(std::stop_token{}));
		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			EXPECT_FALSE(gl_pDataContainerFinnhubStock->GetItem(i)->IsUpdateDayLineDB()) << "此标识被重置";
		}
	}

	TEST_F(CWorldMarketTest, TestUpdateForexSymbolDB) {
		auto pForexSymbol = make_shared<CFinnhubForex>();
		pForexSymbol->SetSymbol(string_view("Test")); // 新符号
		pForexSymbol->SetExchange(string_view("Test"));
		pForexSymbol->SetUpdateProfileDB(true);
		pForexSymbol->SetNewStock(true);
		EXPECT_FALSE(gl_pDataFinnhubForexSymbol->IsSymbol(pForexSymbol));
		gl_pDataFinnhubForexSymbol->Add(pForexSymbol);
		pForexSymbol = gl_pDataFinnhubForexSymbol->GetItem("OANDA:GBP_ZAR"); // 第二个现存的符号
		auto exchange = pForexSymbol->GetExchange();
		pForexSymbol->SetExchange(string_view("CN"));
		pForexSymbol->SetUpdateProfileDB(true);

		gl_pDataFinnhubForexSymbol->UpdateProfileDB(std::stop_token{});

		using namespace StockMarket;
		const auto& t = FinnhubForexSymbol{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);

		auto result2 = db(select(all_of(t)).from(t).where(t.Symbol == std::string("OANDA:GBP_ZAR")));
		size_t rows2 = result2.size();
		EXPECT_EQ(rows2, 1);
		auto& row2 = result2.front();
		EXPECT_EQ(row2.Exchange, "CN");
		db(update(t).set(t.Exchange = exchange).where(t.Symbol == std::string("OANDA:GBP_ZAR")));

		auto result = db(select(all_of(t)).from(t).where(t.Symbol == std::string("Test")));
		size_t rows = result.size();
		EXPECT_EQ(rows, 1) << "存入了新符号";
		db(sqlpp::delete_from(t).where(t.Symbol == std::string("Test")));
		tx.commit();

		// 恢复原状
		pForexSymbol = gl_pDataFinnhubForexSymbol->GetItem("Test");
		EXPECT_TRUE(pForexSymbol != nullptr);
		gl_pDataFinnhubForexSymbol->Delete(pForexSymbol);
	}

	TEST_F(CWorldMarketTest, TestUpdateFinnhubCryptoSymbolDB) {
		auto pCryptoSymbol = make_shared<CFinnhubCrypto>();
		pCryptoSymbol->SetSymbol(string_view("Test")); // 新符号
		pCryptoSymbol->SetExchange(string_view("Test"));
		pCryptoSymbol->SetUpdateProfileDB(true);
		pCryptoSymbol->SetNewStock(true);
		EXPECT_FALSE(gl_pDataFinnhubCryptoSymbol->IsSymbol(pCryptoSymbol));
		gl_pDataFinnhubCryptoSymbol->Add(pCryptoSymbol);
		pCryptoSymbol = gl_pDataFinnhubCryptoSymbol->GetItem("BINANCE:USDTUAH"); // 第二个现存的符号
		auto exchange = pCryptoSymbol->GetExchange();
		pCryptoSymbol->SetExchange(string_view("CN"));
		pCryptoSymbol->SetUpdateProfileDB(true);

		gl_pDataFinnhubCryptoSymbol->UpdateProfileDB(std::stop_token{});

		using namespace StockMarket;
		const auto& t = FinnhubCryptoSymbol{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);

		auto result2 = db(select(all_of(t)).from(t).where(t.Symbol == std::string("BINANCE:USDTUAH")));
		size_t rows2 = result2.size();
		EXPECT_EQ(rows2, 1);
		auto& row2 = result2.front();
		EXPECT_EQ(row2.Exchange, "CN");
		db(update(t).set(t.Exchange = exchange).where(t.Symbol == std::string("BINANCE:USDTUAH")));

		auto result = db(select(all_of(t)).from(t).where(t.Symbol == std::string("Test")));
		size_t rows = result.size();
		EXPECT_EQ(rows, 1) << "存入了新符号";
		db(sqlpp::delete_from(t).where(t.Symbol == std::string("Test")));
		tx.commit();

		// 恢复原状
		pCryptoSymbol = gl_pDataFinnhubCryptoSymbol->GetItem("Test");
		EXPECT_TRUE(pCryptoSymbol != nullptr);
		gl_pDataFinnhubCryptoSymbol->Delete(pCryptoSymbol);
	}

	TEST_F(CWorldMarketTest, TestUpdateTiingoStockDB) {
		EXPECT_FALSE(gl_pDataContainerTiingoStock->IsUpdateProfileDB());
		EXPECT_TRUE(gl_systemConfiguration.IsPaidTypeTiingoAccount()) << "函数UpdateProfile只运行在付费账户状态下";

		auto pTiingoStock = make_shared<CTiingoStock>(); // 这个是数据库中已存在的证券
		pTiingoStock->SetActive(true);
		pTiingoStock->SetIsADR(false);
		pTiingoStock->SetSicCode(1002);
		pTiingoStock->SetCompanyFinancialStatementUpdateDate(toLocalDays(20210101));
		pTiingoStock->SetCompanyWebSite("");
		pTiingoStock->SetLocation("");
		pTiingoStock->SetName(""); //
		pTiingoStock->SetReportingCurrency("");
		pTiingoStock->SetSECFilingWebSite("");
		pTiingoStock->SetSicIndustry("");
		pTiingoStock->SetSicSector("Test"); // 用于删除
		pTiingoStock->SetSymbol(string_view("A")); // 已存在代码
		pTiingoStock->SetTiingoIndustry("");
		pTiingoStock->SetTiingoPermaTicker("");
		pTiingoStock->SetTiingoSector("");
		pTiingoStock->SetUpdateProfileDB(true);
		gl_pDataContainerTiingoStock->UpdateProfile(pTiingoStock);

		pTiingoStock = make_shared<CTiingoStock>();
		pTiingoStock->SetActive(true);
		pTiingoStock->SetIsADR(false);
		pTiingoStock->SetSicCode(1002);
		pTiingoStock->SetCompanyFinancialStatementUpdateDate(toLocalDays(20210101));
		pTiingoStock->SetCompanyWebSite("www.abc.com");
		pTiingoStock->SetLocation("Irvine CA USA");
		pTiingoStock->SetName("ABCDE"); // 新代码
		pTiingoStock->SetReportingCurrency("US Dollar");
		pTiingoStock->SetSECFilingWebSite("abc");
		pTiingoStock->SetSicIndustry("Computer Science");
		pTiingoStock->SetSicSector("Test");
		pTiingoStock->SetSymbol(string_view("ABCDEF")); // 新代码
		pTiingoStock->SetTiingoIndustry("Computer");
		pTiingoStock->SetTiingoPermaTicker("abcdefg");
		pTiingoStock->SetTiingoSector("gfedcba");
		pTiingoStock->SetUpdateProfileDB(true);
		gl_pDataContainerTiingoStock->Add(pTiingoStock);

		EXPECT_TRUE(gl_pDataContainerTiingoStock->IsUpdateProfileDB()) << "更新了两个股票";

		gl_pDataContainerTiingoStock->UpdateProfileDB(std::stop_token{}); // 更新代码集

		// 恢复原状
		using namespace StockMarket;
		const auto& t = TiingoStockProfile{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);
		auto result = db(select(all_of(t)).from(t).order_by(t.Symbol.asc()).where(t.SICSector == std::string("Test")));
		size_t rows = result.size();
		EXPECT_EQ(rows, 2);
		EXPECT_EQ(result.front().Symbol, "A");
		result.pop_front();
		EXPECT_EQ(result.front().Symbol, "ABCDEF");

		db(update(t).set(t.SICSector = std::string("")).where(t.Symbol == std::string("A")));
		db(delete_from(t).where(t.Symbol == std::string("ABCDEF")));
		tx.commit();

		gl_pDataContainerTiingoStock->Delete(pTiingoStock);
	}

	TEST_F(CWorldMarketTest, TestUpdateForexExchangeDB) {
		const string strSymbol = "Test";

		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->IsNeedUpdate());
		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->UpdateDB()) << "没有新Forex Exchange";

		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->IsExchange(strSymbol)); // 确保是一个新股票代码
		gl_pDataContainerFinnhubForexExchange->Add(strSymbol);
		EXPECT_TRUE(gl_pDataContainerFinnhubForexExchange->IsNeedUpdate());
		EXPECT_TRUE(gl_pDataContainerFinnhubForexExchange->UpdateDB());

		using namespace StockMarket;
		const auto& t = FinnhubForexExchange{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);

		auto result = db(select(all_of(t)).from(t).where(t.code == "Test"));
		auto rows = result.size();
		EXPECT_EQ(rows, 1);
		db(sqlpp::delete_from(t).where(t.code == "Test"));
		tx.commit();

		// 恢复原状
		gl_pDataContainerFinnhubForexExchange->Delete(strSymbol);
		gl_pDataContainerFinnhubForexExchange->SetLastSize(gl_pDataContainerFinnhubForexExchange->Size());
		EXPECT_FALSE(gl_pDataContainerFinnhubForexExchange->IsNeedUpdate());
	}

	TEST_F(CWorldMarketTest, TestUpdateCryptoExchangeDB) {
		const string sSymbol = "Test";

		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->IsNeedUpdate());
		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->UpdateDB()) << "没有新Crypto Exchange";

		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->IsExchange(sSymbol)); // 确保是一个新Crypto代码
		gl_pDataContainerFinnhubCryptoExchange->Add(sSymbol);
		EXPECT_TRUE(gl_pDataContainerFinnhubCryptoExchange->IsNeedUpdate());
		EXPECT_TRUE(gl_pDataContainerFinnhubCryptoExchange->UpdateDB());

		using namespace StockMarket;
		const auto& t = FinnhubCryptoExchange{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);

		auto result = db(select(all_of(t)).from(t).where(t.code == "Test"));
		auto rows = result.size();
		EXPECT_EQ(rows, 1);
		db(sqlpp::delete_from(t).where(t.code == "Test"));
		tx.commit();

		// 恢复原状
		gl_pDataContainerFinnhubCryptoExchange->Delete(sSymbol);
		gl_pDataContainerFinnhubCryptoExchange->SetLastSize(gl_pDataContainerFinnhubCryptoExchange->Size());
		EXPECT_FALSE(gl_pDataContainerFinnhubCryptoExchange->IsNeedUpdate());
	}

	TEST_F(CWorldMarketTest, TestUpdateEconomicCalendarDB) {
		CEconomicCalendar economicCalendar;
		vector<CEconomicCalendar> vEconomicCalendar;

		economicCalendar.m_strCountry = "USA";
		economicCalendar.m_strTime = "20200101";
		economicCalendar.m_strEvent = "abc";
		economicCalendar.m_dActual = 1.0;
		economicCalendar.m_dEstimate = 2.0;
		economicCalendar.m_dPrev = 3.0;
		economicCalendar.m_strImpact = "s";
		economicCalendar.m_strUnit = "USD";

		vEconomicCalendar.push_back(economicCalendar);

		EXPECT_TRUE(gl_pDataContainerFinnhubEconomicCalendar->Update(vEconomicCalendar));
		EXPECT_TRUE(gl_pDataContainerFinnhubEconomicCalendar->UpdateDB());

		// 测试并恢复原状
		using namespace StockMarket;
		const auto& t = FinnhubEconomicCalendar{};
		auto db = gl_dbStockMarket.get();
		auto tx = sqlpp::start_transaction(db);

		auto result = db(select(all_of(t)).from(t).where(t.Country == std::string("USA") && t.Time == "20200101" && t.Event == std::string("abc")));
		auto rows = result.size();
		auto& row = result.front();
		EXPECT_FALSE(rows == 0);

		EXPECT_EQ(row.Country, "USA");
		EXPECT_EQ(row.Time, "20200101");
		EXPECT_EQ(row.Event, "abc");
		EXPECT_DOUBLE_EQ(row.Actual, 1.0);
		EXPECT_DOUBLE_EQ(row.Estimate, 2.0);
		EXPECT_DOUBLE_EQ(row.Prev, 3.0);
		EXPECT_EQ(row.Impact, "s");
		EXPECT_EQ(row.Unit, "USD");

		db(delete_from(t));
		tx.commit();
	}

	TEST_F(CWorldMarketTest, TestRebuildEPSSurprise) {
		CFinnhubStockPtr pStock;
		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			pStock->SetLastEPSSurpriseUpdateDate(toLocalDays(20200101));
			pStock->m_fUpdateEPSSurprise = false;
		}
		gl_pFinnhubDataSource->SetUpdateEPSSurprise(false);

		gl_pWorldMarket->RebuildEPSSurprise();

		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			EXPECT_EQ(pStock->GetLastEPSSurpriseUpdateDate(), toLocalDays(19800101));
			EXPECT_TRUE(pStock->m_fUpdateEPSSurprise);
		}
		EXPECT_TRUE(gl_pFinnhubDataSource->IsUpdateEPSSurprise());
	}

	TEST_F(CWorldMarketTest, TestRebuildPeer) {
		CFinnhubStockPtr pStock;
		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			pStock->SetPeerUpdateDate(toLocalDays(20200101));
			pStock->SetUpdatePeer(false);
			pStock->SetUpdateProfileDB(false);
		}
		gl_pFinnhubDataSource->SetUpdatePeer(false);

		gl_pWorldMarket->RebuildPeer();

		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			EXPECT_EQ(pStock->GetPeerUpdateDate(), toLocalDays(19800101));
			EXPECT_TRUE(pStock->IsUpdatePeer());
			EXPECT_TRUE(pStock->IsUpdateProfileDB());
		}
		EXPECT_TRUE(gl_pFinnhubDataSource->IsUpdatePeer());

		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			pStock->SetUpdatePeer(true);
			pStock->SetUpdateProfileDB(false);
		}
	}

	TEST_F(CWorldMarketTest, TestRebuildStockDayLine) {
		CFinnhubStockPtr pStock;
		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			pStock->SetDayLineStartDate(toLocalDays(20200101));
			pStock->SetDayLineEndDate(toLocalDays(20200101));
			pStock->SetUpdateDayLine(false);
			pStock->SetUpdateProfileDB(false);
		}
		gl_pFinnhubDataSource->SetUpdateStockProfile(false);

		gl_pWorldMarket->RebuildStockDayLineDB();

		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			EXPECT_EQ(pStock->GetDayLineStartDate(), toLocalDays(29900101));
			EXPECT_EQ(pStock->GetDayLineEndDate(), toLocalDays(19800101));
			EXPECT_TRUE(pStock->IsUpdateDayLine());
			EXPECT_TRUE(pStock->IsUpdateProfileDB());
		}
		EXPECT_TRUE(gl_pFinnhubDataSource->IsUpdateStockProfile());

		for (size_t i = 0; i < gl_pDataContainerFinnhubStock->Size(); i++) {
			pStock = gl_pDataContainerFinnhubStock->GetItem(i);
			pStock->SetUpdateProfileDB(false);
		}
	}

	TEST_F(CWorldMarketTest, TestUpdateTiingoIndustry) {
		EXPECT_THAT(gl_pWorldMarket->UpdateTiingoIndustry(std::stop_token{}), IsFalse());
	}

	TEST_F(CWorldMarketTest, TestUpdateSicIndustry) {
		EXPECT_THAT(gl_pWorldMarket->UpdateSicIndustry(), IsFalse());
	}

	TEST_F(CWorldMarketTest, TestUpdateNaicsIndustry) {
		EXPECT_THAT(gl_pWorldMarket->UpdateNaicsIndustry(), IsFalse());
	}

	TEST_F(CWorldMarketTest, TestTaskCreateTask1) {
		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());

		gl_pWorldMarket->TEST_SetMarketTime(local_seconds(1h + 0min + 10s));
		gl_pWorldMarket->TaskCreateTask();

		EXPECT_FALSE(gl_pWorldMarket->IsMarketTaskEmpty());
		auto pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_CHECK_SYSTEM_READY_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_PROCESS_WEB_SOCKET_DATA_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1h + 10s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_ALPACA_INQUIRE_DAYlINE_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1h + 35s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_UPDATE_DB_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1h + 40s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_TIINGO_INQUIRE_IEX_TOP_OF_BOOK_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1h + 1min + 00s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_MONITOR_ALL_WEB_SOCKET_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1h + 2min + 00s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_CALCULATE_NASDAQ100_200MA_UPDOWN_RATE_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1h + 03min +00s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_TIINGO_INQUIRE_DAYlINE_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1h + 04min + 10s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_RESET_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime());
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_CREATE_TASK_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(24h));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());
	}

	TEST_F(CWorldMarketTest, TestTaskCreateTask2) {
		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());

		gl_pWorldMarket->TEST_SetMarketTime(gl_pWorldMarket->GetResetTime() + 1min + 10s);
		gl_pWorldMarket->TaskCreateTask();

		EXPECT_FALSE(gl_pWorldMarket->IsMarketTaskEmpty());
		auto pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_CHECK_SYSTEM_READY_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(1s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_PROCESS_WEB_SOCKET_DATA_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime() + 1min + 10s);
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_ALPACA_INQUIRE_DAYlINE_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime() + 1min + 35s);
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_UPDATE_DB_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime() + 1min + 40s);
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_TIINGO_INQUIRE_IEX_TOP_OF_BOOK_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime() + 2min);
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_MONITOR_ALL_WEB_SOCKET_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime() + 3min + 00s);
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_CALCULATE_NASDAQ100_200MA_UPDOWN_RATE_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime() + 4min + 00s);
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_TIINGO_INQUIRE_DAYlINE_);
		EXPECT_EQ(pTask->GetTime(), gl_pWorldMarket->GetResetTime() + 5min + 10s);
		gl_pWorldMarket->DiscardCurrentMarketTask();

		pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_CREATE_TASK_);
		EXPECT_EQ(pTask->GetTime(), local_seconds(24h));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());
	}

	TEST_F(CWorldMarketTest, TestTaskProcessWebSocketData1) {
		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());

		gl_pWorldMarket->TEST_SetMarketTime(GetPrevTime(gl_pWorldMarket->GetResetTime(), 0h, 2min, 1s));
		gl_pWorldMarket->TaskProcessWebSocketData();

		EXPECT_FALSE(gl_pWorldMarket->IsMarketTaskEmpty());
		const auto pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_PROCESS_WEB_SOCKET_DATA_);
		EXPECT_EQ(pTask->GetTime(), GetNextTime(gl_pWorldMarket->GetResetTime(), 0h, 5min, 1s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());
	}

	TEST_F(CWorldMarketTest, TestTaskProcessWebSocketData2) {
		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());

		gl_pWorldMarket->TEST_SetMarketTime(GetPrevTime(gl_pWorldMarket->GetResetTime(), 0h, 2min, 1s));
		gl_pWorldMarket->TaskProcessWebSocketData();

		EXPECT_FALSE(gl_pWorldMarket->IsMarketTaskEmpty());
		const auto pTask = gl_pWorldMarket->GetMarketTask();
		EXPECT_EQ(pTask->GetType(), WORLD_MARKET_PROCESS_WEB_SOCKET_DATA_);
		EXPECT_EQ(pTask->GetTime(), GetNextTime(gl_pWorldMarket->GetResetTime(), 0h, 5min, 1s));
		gl_pWorldMarket->DiscardCurrentMarketTask();

		EXPECT_TRUE(gl_pWorldMarket->IsMarketTaskEmpty());
	}

	TEST_F(CWorldMarketTest, TestGetFinnhubWebSocketSymbols) {
		const vector<string> vString = gl_pWorldMarket->GetFinnhubWebSocketSymbols();

		EXPECT_EQ(vString.at(0), "A");
		EXPECT_EQ(vString.at(1), "AA");
		EXPECT_EQ(vString.at(2), "AAL");
		EXPECT_EQ(vString.at(3), "AAPL");

		EXPECT_EQ(vString.at(4), "FXCM:USD/JPY");
		EXPECT_EQ(vString.at(5), "IC MARKETS:1");
		EXPECT_EQ(vString.at(6), "OANDA:AUD_SGD");

		EXPECT_EQ(vString.at(7), "BINANCE:IDEXBUSD");
		EXPECT_EQ(vString.at(8), "BINANCE:MDAETH");
		EXPECT_EQ(vString.at(9), "BINANCE:OCEANBTC");
	}
}
