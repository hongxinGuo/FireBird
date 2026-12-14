#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"

#include "FinnhubInquiryType.h"

#include "ProductFinnhub.h"
#include "InaccessibleSymbol.h"
#include "SystemMessage.h"

using std::make_shared;

using namespace testing;

namespace FireBirdTest {
	class CFinnhubProductTest : public Test {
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
			gl_finnhubInaccessibleExchange.SetUpdateDB(false);
			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
		CProductFinnhub finnhubProduct;
	};

	TEST_F(CFinnhubProductTest, TestCheckNoRightToAccess1) {
		const string str = R"({"no error":"You don't have access to this resource."})";
		EXPECT_FALSE(finnhubProduct.IsNoRightToAccess());
		finnhubProduct.SetReceivedDataStatus(NO_ACCESS_RIGHT_);
		EXPECT_TRUE(finnhubProduct.IsNoRightToAccess());

		EXPECT_TRUE(finnhubProduct.Test_checkAccessRight_(str)) << "有权读取";
		EXPECT_FALSE(finnhubProduct.IsNoRightToAccess());
	}

	TEST_F(CFinnhubProductTest, TestCheckNoRightToAccess2) {
		const string str = R"({"error":"You don't have access to this resource."})";
		EXPECT_FALSE(finnhubProduct.IsNoRightToAccess());

		EXPECT_FALSE(finnhubProduct.Test_checkAccessRight_(str)) << "无权读取";
		EXPECT_TRUE(finnhubProduct.IsNoRightToAccess()) << "重置此状态";
	}

	TEST_F(CFinnhubProductTest, TestAddInaccessibleExchange) {
		finnhubProduct.SetInquireType(STOCK_SYMBOLS_);
		finnhubProduct.SetInquiringExchange("AA"); // 新的交易所代码

		finnhubProduct.AddInaccessibleSymbol();

		CInaccessiblePtr pExchange = gl_finnhubInaccessibleExchange.GetInaccessible(STOCK_SYMBOLS_);
		EXPECT_TRUE(pExchange->HaveSymbol("AA"));
		EXPECT_EQ(pExchange->Size(), 1) << "增加了一个交易所";

		finnhubProduct.SetInquireType(STOCK_SYMBOLS_);
		finnhubProduct.SetInquiringExchange("AB"); // 新的交易所代码

		finnhubProduct.AddInaccessibleSymbol();

		pExchange = gl_finnhubInaccessibleExchange.GetInaccessible(STOCK_SYMBOLS_);
		EXPECT_TRUE(pExchange->HaveSymbol("AB"));
		EXPECT_EQ(pExchange->Size(), 2) << "增加第二个交易所";

		finnhubProduct.SetInquireType(STOCK_SYMBOLS_);
		finnhubProduct.SetInquiringExchange("AB"); // 已存在于数据集中的交易所代码

		finnhubProduct.AddInaccessibleSymbol();

		pExchange = gl_finnhubInaccessibleExchange.GetInaccessible(STOCK_SYMBOLS_);
		EXPECT_TRUE(pExchange->HaveSymbol("AB"));
		EXPECT_EQ(pExchange->Size(), 2) << "AB交易所已存在于数据集中，故而没有增加";

		// 恢复原状
		pExchange->DeleteSymbol("AA");
		pExchange->DeleteSymbol("AB");

		gl_finnhubInaccessibleExchange.SetUpdateDB(false);
	}

	TEST_F(CFinnhubProductTest, TestCheckWebData1) {
		string s = R"({"error":"You don't have access to this resource."})";
		finnhubProduct.SetInquireType(STOCK_SYMBOLS_);

		finnhubProduct.CheckWebData(s);
		EXPECT_EQ(ERROR_FINNHUB_NO_RIGHT_TO_ACCESS_, finnhubProduct.GetErrorMessage());
		EXPECT_EQ(finnhubProduct.GetReceivedDataStatus(), NO_ACCESS_RIGHT_);
		EXPECT_TRUE(finnhubProduct.IsNoRightToAccess());
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);

		EXPECT_EQ(gl_finnhubInaccessibleExchange.GetInaccessible(STOCK_SYMBOLS_)->Size(), 1);
		EXPECT_STREQ(gl_finnhubInaccessibleExchange.GetInaccessible(STOCK_SYMBOLS_)->GetSymbol(0).c_str(), "ALL");

		// 恢复原状
		gl_systemMessage.PopInnerSystemInformationMessage();
		gl_finnhubInaccessibleExchange.GetInaccessible(STOCK_SYMBOLS_)->DeleteSymbol("ALL");
	}

	TEST_F(CFinnhubProductTest, TestCheckWebData2) {
		string s = R"({"error":"Please use an API key."})";

		finnhubProduct.CheckWebData(s);
		EXPECT_EQ(ERROR_FINNHUB_MISSING_API_KEY_, finnhubProduct.GetErrorMessage());
		EXPECT_EQ(gl_systemMessage.PopErrorMessage(), "finnhub missing API key");
	}

	TEST_F(CFinnhubProductTest, TestCheckWebData3) {
		string s = R"({"error":"Not Handled"})";
		finnhubProduct.SetInquireType(STOCK_SYMBOLS_);

		finnhubProduct.CheckWebData(s);
		EXPECT_EQ(ERROR_FINNHUB_NOT_HANDLED_, finnhubProduct.GetErrorMessage());
		EXPECT_EQ(gl_systemMessage.InnerSystemInfoSize(), 1);
		EXPECT_EQ(gl_systemMessage.PopInnerSystemInformationMessage(), "error not processed:{\"error\":\"Not Handled\"}");

		// 恢复原状
	}

	TEST_F(CFinnhubProductTest, TestCheckWebData4) {
		string s = R"({"no error":"Please use an API key."})";

		finnhubProduct.CheckWebData(s);
		EXPECT_EQ(ERROR_NO_ERROR_, finnhubProduct.GetErrorMessage()) << "非错误信息，正常返回";
	}

	TEST_F(CFinnhubProductTest, TestCheckWebData6) {
		string s = R"({"no error":"Please use an API key."})";

		finnhubProduct.CheckWebData(s);
		EXPECT_EQ(ERROR_NO_ERROR_, finnhubProduct.GetErrorMessage()) << "HTTPStatusCode == 200，正常返回";
	}
}
