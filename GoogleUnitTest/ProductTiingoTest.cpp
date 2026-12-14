#include "pch.h"

#include <gtest/gtest.h>
#include "GeneralCheck.h"
#include "InaccessibleSymbol.h"

#include "WorldMarket.h"
#include "TiingoDataSource.h"
#include "ProductTiingo.h"
#include "SystemConfiguration.h"
#include "SystemMessage.h"

using namespace testing;

namespace FireBirdTest {
	class CProductTiingoTest : public Test {
	protected:
		static void SetUpTestSuite() {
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

	protected:
		CProductTiingo productTiingo;
	};

	TEST_F(CProductTiingoTest, TestCheckWebData1) {
		productTiingo.CheckWebData("abcde");
		EXPECT_EQ(productTiingo.GetErrorMessage(), ERROR_TIINGO_NOT_HANDLED_);
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);

		// 恢复原状
		gl_systemMessage.PopInnerSystemInformationMessage();
	}

	TEST_F(CProductTiingoTest, TestCheckWebData2) {
		string s = R"({"detail":"You do not have permission to access the News API"})"; // 无权申请
		productTiingo.SetStatusCode(403);

		productTiingo.CheckWebData(s);
		EXPECT_EQ(productTiingo.GetErrorMessage(), ERROR_TIINGO_NO_RIGHT_TO_ACCESS_);
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);

		// 恢复原状
		gl_systemMessage.PopInnerSystemInformationMessage();
	}
	TEST_F(CProductTiingoTest, TestCheckWebData3) {
		string s = R"({"detail":"Please supply a token"})"; // 无权申请
		productTiingo.SetStatusCode(403);

		productTiingo.CheckWebData(s);
		EXPECT_EQ(productTiingo.GetErrorMessage(), ERROR_TIINGO_MISSING_API_KEY_);
		EXPECT_EQ(gl_systemMessage.ErrorMessageSize(), 1);
		EXPECT_EQ(gl_systemMessage.PopErrorMessage(), "Tiingo missing API key");

		// 恢复原状
		//gl_systemMessage.PopErrorMessage();
	}

	TEST_F(CProductTiingoTest, TestCheckWebData4) {
		string s = R"({"detail":"Error: Free and Power plans are limited to the DOW 30. If you would like access to all supported tickers, then please E-mail support@tiingo.com to get the Fundamental Data API added as an add-on service."})"; // 无权申请
		productTiingo.SetStatusCode(403);

		productTiingo.CheckWebData(s);
		EXPECT_EQ(productTiingo.GetErrorMessage(), ERROR_TIINGO_ADD_ON_PERMISSION_NEEDED_);
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);
		EXPECT_FALSE(gl_systemConfiguration.IsTiingoAccountAddOnPaid());

		// 恢复原状
		gl_systemConfiguration.SetTiingoAccountAddOnPaid(true);
		gl_systemMessage.PopInnerSystemInformationMessage();
	}

	TEST_F(CProductTiingoTest, TestCheckWebData5) {
		string s = R"({"detail":"Not handled"})"; // 无权申请

		productTiingo.CheckWebData(s);
		EXPECT_EQ(productTiingo.GetErrorMessage(), ERROR_TIINGO_NOT_HANDLED_);
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);

		// 恢复原状
		gl_systemMessage.PopInnerSystemInformationMessage();
	}

	TEST_F(CProductTiingoTest, TestCheckWebData6) {
		string s = R"({"detail":"Not found."})"; // 没找到
		productTiingo.SetStatusCode(404);
		productTiingo.SetInquireType(TIINGO_STOCK_DAILY_META_);
		productTiingo.SetInquiringSymbol("TZUP");

		EXPECT_FALSE(gl_tiingoInaccessibleStock.IsInaccessible(TIINGO_STOCK_DAILY_META_, "TZUP"));

		productTiingo.CheckWebData(s);
		EXPECT_EQ(productTiingo.GetErrorMessage(), ERROR_TIINGO_SYMBOL_NOT_FOUND_);
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);

		EXPECT_TRUE(gl_tiingoInaccessibleStock.IsInaccessible(TIINGO_STOCK_DAILY_META_, "TZUP"));

		// 恢复原状
		gl_tiingoInaccessibleStock.DeleteInaccessible(TIINGO_STOCK_DAILY_META_, "TZUP");
		gl_systemMessage.PopInnerSystemInformationMessage();
	}

	TEST_F(CProductTiingoTest, TestCheckWebData7) {
		string s = R"({"detail":"Error: Ticker 'TZUP' not found"})"; // 没找到
		productTiingo.SetStatusCode(404);
		productTiingo.SetInquireType(STOCK_PRICE_CANDLES_);
		productTiingo.SetInquiringSymbol("TZUP");

		EXPECT_FALSE(gl_tiingoInaccessibleStock.IsInaccessible(STOCK_PRICE_CANDLES_, "TZUP"));

		productTiingo.CheckWebData(s);

		EXPECT_EQ(productTiingo.GetErrorMessage(), ERROR_TIINGO_SYMBOL_NOT_FOUND_);
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);

		EXPECT_TRUE(gl_tiingoInaccessibleStock.IsInaccessible(STOCK_PRICE_CANDLES_, "TZUP"));
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);

		// 恢复原状
		gl_tiingoInaccessibleStock.DeleteInaccessible(STOCK_PRICE_CANDLES_, "TZUP");
		gl_systemMessage.PopInnerSystemInformationMessage();
	}
}
