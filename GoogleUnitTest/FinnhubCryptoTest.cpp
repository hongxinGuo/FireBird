#include "pch.h"

#include <gtest/gtest.h>

#include "WorldMarket.h"
#include "GeneralCheck.h"

#include "FinnhubCrypto.h"
#include "ContainerCryptoDayLine.h"
#include "TimeConvert.h"

#include <sqlpp23/sqlpp23.h>
#include "StockMarketSQLTable.h"

#include "dataBaseConnector.h"

using namespace testing;
using namespace std;

namespace FireBirdTest {
	class CFinnhubCryptoSymbolTest : public ::testing::Test {
	protected:
		static void SetUpTestSuite() { // 本测试类的初始化函数
			SCOPED_TRACE("");
			GeneralCheck();
		}

		static void TearDownTestSuite() {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		void SetUp() override {
			SCOPED_TRACE("");
			GeneralCheck();
		}

		void TearDown() override {
			// clearUp
			SCOPED_TRACE("");
			GeneralCheck();
		}
	};

	TEST_F(CFinnhubCryptoSymbolTest, TestInitialize) {
		CFinnhubCrypto FinnhubCryptoSymbol;
		EXPECT_EQ(FinnhubCryptoSymbol.GetDescription(), " ");
		EXPECT_EQ(FinnhubCryptoSymbol.GetDisplaySymbol(), " ");
		EXPECT_EQ(FinnhubCryptoSymbol.GetSymbol(), " ");
		EXPECT_EQ(FinnhubCryptoSymbol.GetExchange(), " ");
		EXPECT_EQ(FinnhubCryptoSymbol.GetDayLineStartDate(), toLocalDays(29900101));
		EXPECT_EQ(FinnhubCryptoSymbol.GetDayLineEndDate(), toLocalDays(19800101));
		EXPECT_TRUE(FinnhubCryptoSymbol.IsUpdateDayLine());
		EXPECT_FALSE(FinnhubCryptoSymbol.IsUpdateDayLineDB());
		EXPECT_FALSE(FinnhubCryptoSymbol.IsUpdateProfileDB());
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetRatio) {
		const CFinnhubCrypto symbol;

		EXPECT_EQ(symbol.GetRatio(), 1000);
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetDescription) {
		CFinnhubCrypto symbol;

		symbol.SetDescription(string_view("abcdefg"));
		EXPECT_EQ(symbol.GetDescription(), "abcdefg");
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetDisplaySymbol) {
		CFinnhubCrypto symbol;

		symbol.SetDisplaySymbol(string_view("abcdefg"));
		EXPECT_EQ(symbol.GetDisplaySymbol(), "abcdefg");
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetSymbol) {
		CFinnhubCrypto symbol;

		symbol.SetSymbol(string_view("abcdefg"));
		EXPECT_EQ(symbol.GetSymbol(), "abcdefg");
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetDayLineStartDate) {
		CFinnhubCrypto symbol;

		symbol.SetDayLineStartDate(toLocalDays(20202020));
		EXPECT_EQ(symbol.GetDayLineStartDate(), toLocalDays(20202020));
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetDayLineEndDate) {
		CFinnhubCrypto symbol;

		symbol.SetDayLineEndDate(toLocalDays(10101010));
		EXPECT_EQ(symbol.GetDayLineEndDate(), toLocalDays(10101010));
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetUpdateDayLineDB) {
		CFinnhubCrypto symbol;

		EXPECT_FALSE(symbol.IsUpdateDayLineDB());
		symbol.SetUpdateDayLineDB(true);
		EXPECT_TRUE(symbol.IsUpdateDayLineDB());
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestSetCheckDayLineStatus) {
		CFinnhubCrypto symbol;

		symbol.SetUpdateDayLine(true);
		symbol.SetDayLineEndDate(gl_pWorldMarket->GetLastTradeDate());
		symbol.SetCheckingDayLineStatus();
		EXPECT_FALSE(symbol.IsUpdateDayLine());
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestHaveNewDayLineData) {
		CFinnhubCrypto symbol;
		CDayLinesPtr pvDayLine = make_shared<vector<CDayLine>>();

		CDayLine dayLine;
		dayLine.SetDate(20200102);
		dayLine.SetClose(100); // 确保此数据为有效数据
		pvDayLine->push_back(dayLine);

		EXPECT_FALSE(symbol.HaveNewDayLineData());
		symbol.UpdateDayLine(pvDayLine);
		symbol.SetDayLineEndDate(toLocalDays(20200101)); // 比日线最新数据旧
		EXPECT_TRUE(symbol.HaveNewDayLineData());
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestUpdateDayLineStartEndDate) {
		CFinnhubCrypto symbol;
		CDayLinesPtr pvDayLine = make_shared<vector<CDayLine>>();

		symbol.SetDayLineEndDate(local_days{ year_month_day{ 1990y / 01 / 01 } });
		symbol.SetDayLineStartDate(local_days{ year_month_day{ 1990y / 01 / 01 } });
		symbol.UpdateDayLineStartEndDate();
		EXPECT_EQ(symbol.GetDayLineStartDate(), toLocalDays(29900101));
		EXPECT_EQ(symbol.GetDayLineEndDate(), toLocalDays(19800101));

		EXPECT_EQ(symbol.GetDayLineSize(), 0);
		CDayLine dayLine;
		dayLine.SetDate(20200102);
		dayLine.SetClose(100);
		pvDayLine->push_back(dayLine);
		dayLine.SetDate(20200105);
		dayLine.SetClose(100);
		pvDayLine->push_back(dayLine);
		symbol.UpdateDayLine(pvDayLine);
		EXPECT_EQ(symbol.GetDayLineSize(), 2);

		EXPECT_FALSE(symbol.IsUpdateProfileDB());
		symbol.UpdateDayLineStartEndDate();
		EXPECT_EQ(symbol.GetDayLineStartDate(), toLocalDays(20200102));
		EXPECT_EQ(symbol.GetDayLineEndDate(), toLocalDays(20200105));
		EXPECT_TRUE(symbol.IsUpdateProfileDB());

		symbol.UnloadDayLine();
		EXPECT_EQ(symbol.GetDayLineSize(), 0);
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetFinnhubDayLineInquiringString1) {
		CFinnhubCrypto symbol;

		symbol.SetSymbol(string_view("ABCDE"));
		const string str = symbol.GetFinnhubDayLineInquiryParam(123456789);
		EXPECT_EQ(str, "ABCDE&resolution=D&from=91920789&to=123456789") << "91920789比123456789早一年（365天）";
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestGetFinnhubDayLineInquiringString2) {
		CFinnhubCrypto symbol;

		symbol.SetSymbol(string_view("ABCDE"));
		const string str = symbol.GetFinnhubDayLineInquiryParam(1131536000);
		EXPECT_EQ(str, "ABCDE&resolution=D&from=1100000000&to=1131536000") << "365 * 24 * 3600 = 31536000";
	}

	TEST_F(CFinnhubCryptoSymbolTest, TestUpdateDayLineDB) {
		CFinnhubCrypto FinnhubCryptoSymbol, FinnhubCryptoSymbol2;
		CDayLine dayLine;
		CDayLinesPtr pvDayLine = make_shared<vector<CDayLine>>();

		dayLine.SetDate(19800101);
		dayLine.SetClose(100);
		dayLine.SetStockSymbol(string_view("NewSymbol"));
		dayLine.SetExchange(string_view("Test")); // 用于删除测试数据
		pvDayLine->push_back(dayLine);
		FinnhubCryptoSymbol.SetSymbol(string_view("NewSymbol")); // 新代码
		FinnhubCryptoSymbol.UpdateDayLine(pvDayLine);

		FinnhubCryptoSymbol.UpdateDayLineDB();

		using namespace StockMarket;
		const auto& t = FinnhubCryptoDayline{};
		auto db = gl_dbStockMarket.get();
		auto tx = start_transaction(db);

		auto result = db(select(all_of(t)).from(t).where(t.Symbol == "NewSymbol").order_by(t.Date.asc()));
		size_t rows = result.size();
		EXPECT_EQ(rows, 1) << "新存储数据的行数";
		auto& row = result.front();
		EXPECT_EQ(row.Date, 19800101) << "新存储数据的日期";

		db(sqlpp::delete_from(t).where(t.Symbol == "NewSymbol"));
		tx.commit();
	}
}
