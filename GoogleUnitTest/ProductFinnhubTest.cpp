#include "pch.h"

#include <gtest/gtest.h>
#include "GeneralCheck.h"
#include "InaccessibleSymbol.h"
#include "ProductFinnhub.h"

#include "WorldMarket.h"
#include "TiingoDataSource.h"
#include "ProductTiingo.h"
#include "SystemMessage.h"

using namespace testing;

namespace FireBirdTest {
	class CProductFinnhubTest : public Test {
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
		CProductFinnhub productFinnhub;
	};

	TEST_F(CProductFinnhubTest, TestCheckWebData1) {
		string s = R"({"error":"You don't have access to this resource."})";
		productFinnhub.SetStatusCode(403);
		productFinnhub.SetInquiringExchange("All");
		productFinnhub.SetInquireType(STOCK_SYMBOLS_);

		productFinnhub.CheckWebData(s);
		EXPECT_EQ(ERROR_FINNHUB_NO_RIGHT_TO_ACCESS_, productFinnhub.GetErrorMessage());
		EXPECT_TRUE(gl_finnhubInaccessibleExchange.IsUpdateDB());
		auto pExchange = gl_finnhubInaccessibleExchange.GetInaccessible(STOCK_SYMBOLS_);
		EXPECT_EQ(pExchange->Size(), 1);
		EXPECT_TRUE(pExchange->HaveSymbol("All"));

		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);
		auto s2 = gl_systemMessage.PopInnerSystemInformationMessage();
		// 恢复原状
		pExchange->DeleteSymbol("All");
		gl_finnhubInaccessibleExchange.SetUpdateDB(false);
	}

	TEST_F(CProductFinnhubTest, TestCheckWebData2) {
		string s = R"({"error":"Please use an API key."})";

		productFinnhub.CheckWebData(s);
		EXPECT_EQ(ERROR_FINNHUB_MISSING_API_KEY_, productFinnhub.GetErrorMessage());
		EXPECT_EQ(gl_systemMessage.PopErrorMessage(), "finnhub missing API key");
	}

	TEST_F(CProductFinnhubTest, TestCheckWebData3) {
		string s = R"({"error":"Not Handled"})";

		productFinnhub.CheckWebData(s);
		EXPECT_EQ(ERROR_FINNHUB_NOT_HANDLED_, productFinnhub.GetErrorMessage());
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);
		EXPECT_EQ(gl_systemMessage.PopInnerSystemInformationMessage(), "error not processed:{\"error\":\"Not Handled\"}");
		// 恢复原状
	}

	TEST_F(CProductFinnhubTest, TestCheckWebData4) {
		string s = R"({"no error":"Please use an API key."})";

		productFinnhub.CheckWebData(s);
		EXPECT_EQ(ERROR_NO_ERROR_, productFinnhub.GetErrorMessage()) << "非错误信息，正常返回";
	}

	TEST_F(CProductFinnhubTest, TestCheckWebData6) {
		string s = R"({"no error":"Please use an API key."})";

		productFinnhub.CheckWebData(s);
		EXPECT_EQ(ERROR_NO_ERROR_, productFinnhub.GetErrorMessage()) << "HTTPStatusCode == 200，正常返回";

		// 恢复原状
	}
}
