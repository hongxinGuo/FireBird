#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"

#include "WorldMarket.h"
#include "FinnhubStock.h"
#include "SystemMessage.h"

#include "ProductFinnhubCompanyProfileConcise.h"

using namespace testing;
using namespace std;

namespace FireBirdTest {
	class CFinnhubCompanyProfileConciseTest : public Test {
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
			while (gl_systemMessage.ErrorMessageSize() > 0) gl_systemMessage.PopErrorMessage();
			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
		CProductFinnhubCompanyProfileConcise companyProfileConcise;
	};

	TEST_F(CFinnhubCompanyProfileConciseTest, TestInitialize) {
		EXPECT_EQ(companyProfileConcise.GetIndex(), 0);
		EXPECT_EQ(companyProfileConcise.GetInquiryFunction(), "https://finnhub.io/api/v1/stock/profile2");
	}

	TEST_F(CFinnhubCompanyProfileConciseTest, ParseValidProfile) {
		const auto stock = make_shared<CFinnhubStock>();
		const string profile = R"({"country":"US","currency":"USD","exchange":"NASDAQ","ipo":"1980-12-12","marketCapitalization":1415993.5,"name":"Apple Inc.","phone":"14089961010","shareOutstanding":4375.48,"ticker":"AAPL","weburl":"https://www.apple.com/","logo":"https://example.com/logo.png","finnhubIndustry":"Technology"})";

		EXPECT_TRUE(companyProfileConcise.Parse(profile, stock));
		EXPECT_EQ(stock->GetCountry(), "US");
		EXPECT_EQ(stock->GetCurrency(), "USD");
		EXPECT_EQ(stock->GetIPODate(), "1980-12-12");
		EXPECT_DOUBLE_EQ(stock->GetMarketCapitalization(), 1415993.5);
		EXPECT_EQ(stock->GetName(), "Apple Inc.");
		EXPECT_EQ(stock->GetPhone(), "14089961010");
		EXPECT_DOUBLE_EQ(stock->GetShareOutstanding(), 4375.48);
		EXPECT_EQ(stock->GetTicker(), "AAPL");
		EXPECT_EQ(stock->GetWebURL(), "https://www.apple.com/");
		EXPECT_EQ(stock->GetLogo(), "https://example.com/logo.png");
		EXPECT_EQ(stock->GetFinnhubIndustry(), "Technology");
	}

	TEST_F(CFinnhubCompanyProfileConciseTest, ParseEmptyResponseLeavesStockUnchanged) {
		const auto stock = make_shared<CFinnhubStock>();
		stock->SetTicker("ORIGINAL");
		stock->SetName("Original name");

		EXPECT_TRUE(companyProfileConcise.Parse("", stock));
		EXPECT_EQ(stock->GetTicker(), "ORIGINAL");
		EXPECT_EQ(stock->GetName(), "Original name");
	}

	TEST_F(CFinnhubCompanyProfileConciseTest, ParseEmptyObjectLeavesStringFieldsUnchanged) {
		const auto stock = make_shared<CFinnhubStock>();
		stock->SetTicker("ORIGINAL");
		stock->SetName("Original name");

		EXPECT_TRUE(companyProfileConcise.Parse("{}", stock));
		EXPECT_EQ(stock->GetTicker(), "ORIGINAL");
		EXPECT_EQ(stock->GetName(), "Original name");
	}

	TEST_F(CFinnhubCompanyProfileConciseTest, ParseEmptyStringFieldsLeaveExistingValuesUnchanged) {
		const auto stock = make_shared<CFinnhubStock>();
		stock->SetTicker("ORIGINAL");
		stock->SetName("Original name");
		const string profile = R"({"country":"CA","currency":"USD","exchange":"NASDAQ","ipo":"","marketCapitalization":0,"name":"","phone":"","shareOutstanding":0,"ticker":"","weburl":"","logo":"","finnhubIndustry":""})";

		EXPECT_TRUE(companyProfileConcise.Parse(profile, stock));
		EXPECT_EQ(stock->GetCountry(), "CA");
		EXPECT_EQ(stock->GetTicker(), "ORIGINAL");
		EXPECT_EQ(stock->GetName(), "Original name");
	}

	TEST_F(CFinnhubCompanyProfileConciseTest, ParseMalformedProfileReturnsFalse) {
		const auto stock = make_shared<CFinnhubStock>();

		EXPECT_FALSE(companyProfileConcise.Parse(R"({"country":)", stock));
	}

	TEST_F(CFinnhubCompanyProfileConciseTest, ParseWhenAccessIsDeniedDoesNotChangeStock) {
		const auto stock = make_shared<CFinnhubStock>();
		stock->SetTicker("ORIGINAL");
		stock->SetName("Original name");
		companyProfileConcise.SetReceivedDataStatus(NO_ACCESS_RIGHT_);

		EXPECT_TRUE(companyProfileConcise.Parse(R"({"ticker":"AAPL","name":"Apple Inc."})", stock));
		EXPECT_EQ(stock->GetTicker(), "ORIGINAL");
		EXPECT_EQ(stock->GetName(), "Original name");
	}
}
