#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"

#include "WorldMarket.h"
#include "SystemMessage.h"

#include "FinnhubStock.h"
#include "ProductFinnhubCompanyProfile.h"

using namespace testing;
using namespace std;

namespace FireBirdTest {
	class CFinnhubCompanyProfileTest : public Test {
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
			while (gl_systemMessage.ErrorMessageSize() > 0) gl_systemMessage.PopErrorMessage();
			SCOPED_TRACE("");
			GeneralCheck();
		}

	protected:
		CProductFinnhubCompanyProfile companyProfile;
	};

	TEST_F(CFinnhubCompanyProfileTest, TestInitialize) {
		EXPECT_EQ(companyProfile.GetIndex(), 0);
		EXPECT_EQ(companyProfile.GetInquiryFunction(), "https://finnhub.io/api/v1/stock/profile");
	}

	TEST_F(CFinnhubCompanyProfileTest, ParseValidProfile) {
		const auto stock = make_shared<CFinnhubStock>();
		const string profile = R"({"address":"1 Apple Park Way","city":"Cupertino","country":"US","currency":"USD","cusip":"037833100","sedol":"2046251","description":"Technology company","exchange":"NASDAQ","ggroup":"Technology Hardware","gind":"Technology Hardware, Storage & Peripherals","gsector":"Information Technology","gsubind":"Technology Hardware","ipo":"1980-12-12","isin":"US0378331005","marketCapitalization":1415993.5,"naics":"334111","naicsNationalIndustry":"Electronic Computer Manufacturing","naicsSector":"Manufacturing","naicsSubsector":"Computer Manufacturing","name":"Apple Inc.","phone":"14089961010","shareOutstanding":4375.48,"state":"California","ticker":"AAPL","weburl":"https://www.apple.com/","logo":"https://example.com/logo.png","finnhubIndustry":"Technology"})";

		EXPECT_TRUE(companyProfile.Parse(profile, stock));
		EXPECT_EQ(stock->GetAddress(), "1 Apple Park Way");
		EXPECT_EQ(stock->GetCity(), "Cupertino");
		EXPECT_EQ(stock->GetCountry(), "US");
		EXPECT_EQ(stock->GetCurrency(), "USD");
		EXPECT_EQ(stock->GetCusip(), "037833100");
		EXPECT_EQ(stock->GetSedol(), "2046251");
		EXPECT_EQ(stock->GetDescription(), "Technology company");
		EXPECT_EQ(stock->GetGgroup(), "Technology Hardware");
		EXPECT_EQ(stock->GetGind(), "Technology Hardware, Storage & Peripherals");
		EXPECT_EQ(stock->GetGsector(), "Information Technology");
		EXPECT_EQ(stock->GetGsubind(), "Technology Hardware");
		EXPECT_EQ(stock->GetIPODate(), "1980-12-12");
		EXPECT_EQ(stock->GetIsin(), "US0378331005");
		EXPECT_DOUBLE_EQ(stock->GetMarketCapitalization(), 1415993.5);
		EXPECT_EQ(stock->GetNaics(), "334111");
		EXPECT_EQ(stock->GetNaicsNationalIndustry(), "Electronic Computer Manufacturing");
		EXPECT_EQ(stock->GetNaicsSector(), "Manufacturing");
		EXPECT_EQ(stock->GetNaicsSubsector(), "Computer Manufacturing");
		EXPECT_EQ(stock->GetName(), "Apple Inc.");
		EXPECT_EQ(stock->GetPhone(), "14089961010");
		EXPECT_DOUBLE_EQ(stock->GetShareOutstanding(), 4375.48);
		EXPECT_EQ(stock->GetState(), "California");
		EXPECT_EQ(stock->GetTicker(), "AAPL");
		EXPECT_EQ(stock->GetWebURL(), "https://www.apple.com/");
		EXPECT_EQ(stock->GetLogo(), "https://example.com/logo.png");
		EXPECT_EQ(stock->GetFinnhubIndustry(), "Technology");
	}

	TEST_F(CFinnhubCompanyProfileTest, ParseEmptyProfile) {
		const auto stock = make_shared<CFinnhubStock>();
		stock->SetAddress("Existing address");

		EXPECT_TRUE(companyProfile.Parse("{}", stock));
		EXPECT_EQ(stock->GetAddress(), "Existing address");
	}

	TEST_F(CFinnhubCompanyProfileTest, ParseMalformedProfile) {
		const auto stock = make_shared<CFinnhubStock>();

		EXPECT_FALSE(companyProfile.Parse(R"({"address":)", stock));
	}

	TEST_F(CFinnhubCompanyProfileTest, ParseProfileMissingRequiredAddress) {
		const auto stock = make_shared<CFinnhubStock>();

		EXPECT_FALSE(companyProfile.Parse(R"({"city":"Cupertino"})", stock));
	}

	TEST_F(CFinnhubCompanyProfileTest, ParseWhenAccessIsDeniedDoesNotChangeStock) {
		const auto stock = make_shared<CFinnhubStock>();
		stock->SetAddress("Existing address");
		companyProfile.SetReceivedDataStatus(NO_ACCESS_RIGHT_);

		EXPECT_TRUE(companyProfile.Parse(R"({"address":"New address","city":"Cupertino"})", stock));
		EXPECT_EQ(stock->GetAddress(), "Existing address");
	}
}
