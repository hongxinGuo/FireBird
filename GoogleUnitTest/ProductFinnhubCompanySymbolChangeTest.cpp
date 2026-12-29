#include "pch.h"

#include <gtest/gtest.h>

#include "GeneralCheck.h"
#include "FinnhubCompanySymbolChange.h"
#include "FinnhubDataSource.h"
#include "ProductFinnhubCompanySymbolChange.h"
#include "SystemConfiguration.h"
#include "SystemMessage.h"

using namespace testing;

namespace FireBirdTest {
	void ExpectChangesEmpty(const CCompanySymbolChangesPtr& changes) {
		ASSERT_NE(changes, nullptr);
		EXPECT_TRUE(changes->empty());
	}

	class CProductFinnhubCompanySymbolChangeTest : public Test {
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
			while (gl_systemMessage.InformationSize() > 0) gl_systemMessage.PopInformationMessage();
			while (gl_systemMessage.StockMarketInformationSize() > 0) gl_systemMessage.PopStockMarketInformationMessage();
			gl_pFinnhubDataSource->SetUpdateCompanySymbolChange(true);
			//gl_systemConfiguration.ChangeFinnhubAccountTypeToPaid();
			gl_systemConfiguration.SetUpdateDB(false);
			SCOPED_TRACE("");
			GeneralCheck();
		}

		CProductFinnhubCompanySymbolChange product;
	};

	TEST_F(CProductFinnhubCompanySymbolChangeTest, TestInitialize) {
		EXPECT_EQ(gl_systemConfiguration.GetWorldMarketFinnhubInquiryTime().count(), 220);
		EXPECT_EQ(product.GetIndex(), 0);
		EXPECT_EQ(product.GetInquiryFunction(), "https://finnhub.io/api/v1/ca/symbol-change");
	}

	TEST_F(CProductFinnhubCompanySymbolChangeTest, TestParseEmptyAndMalformedData) {
		ExpectChangesEmpty(product.Parse(""));
		ExpectChangesEmpty(product.Parse("{}"));
		ExpectChangesEmpty(product.Parse("[]"));
		ExpectChangesEmpty(product.Parse(R"({"noData":[{"atDate":"2024-01-01"}]})"));
		ExpectChangesEmpty(product.Parse(R"({"data":"invalid"})"));
	}

	TEST_F(CProductFinnhubCompanySymbolChangeTest, TestParseNoAccessData) {
		const string text = R"({"error":"You don't have access to this resource."})";
		EXPECT_FALSE(product.Test_checkAccessRight_(text));
		ExpectChangesEmpty(product.Parse(text));
	}

	TEST_F(CProductFinnhubCompanySymbolChangeTest, TestParseValidData) {
		const string text = R"({"data":[{"atDate":"2024-01-15","newSymbol":"NEW","oldSymbol":"OLD"},{"atDate":"2024-02-20","newSymbol":"NEXT","oldSymbol":"PREV"}]})";

		const CCompanySymbolChangesPtr changes = product.Parse(text);

		ASSERT_NE(changes, nullptr);
		ASSERT_EQ(changes->size(), 2);
		EXPECT_EQ(changes->at(0).m_sTime, "2024-01-15");
		EXPECT_EQ(changes->at(0).m_sNewSymbol, "NEW");
		EXPECT_EQ(changes->at(0).m_sOldSymbol, "OLD");
		EXPECT_EQ(changes->at(1).m_sTime, "2024-02-20");
		EXPECT_EQ(changes->at(1).m_sNewSymbol, "NEXT");
		EXPECT_EQ(changes->at(1).m_sOldSymbol, "PREV");
	}

	TEST_F(CProductFinnhubCompanySymbolChangeTest, TestUpdateSystemStatusPaid) {
		const bool wasPaid = gl_systemConfiguration.IsPaidTypeFinnhubAccount();
		product.SetStatusCode(200);
		product.SetErrorCode(cpr::ErrorCode::OK);
		product.SetReceivedDataStatus(GOOD_DATA_);

		product.UpdateSystemStatus();

		EXPECT_FALSE(gl_pFinnhubDataSource->IsUpdateCompanySymbolChange());
		EXPECT_TRUE(gl_systemConfiguration.IsPaidTypeFinnhubAccount());
		EXPECT_EQ(gl_systemMessage.InformationSize(), 1);
		EXPECT_EQ(gl_systemMessage.PopInformationMessage(), "Finnhub company symbol change updated");
		EXPECT_EQ(gl_systemMessage.StockMarketInformationSize(), 1);
		EXPECT_EQ(gl_systemMessage.PopStockMarketInformationMessage(), "paid finnhub account");
		if (!wasPaid) gl_systemConfiguration.ChangeFinnhubAccountTypeToFree();
	}

	TEST_F(CProductFinnhubCompanySymbolChangeTest, TestUpdateSystemStatusFree) {
		const bool wasPaid = gl_systemConfiguration.IsPaidTypeFinnhubAccount();
		product.SetStatusCode(403);
		product.SetErrorCode(cpr::ErrorCode::OK);
		product.SetReceivedDataStatus(NO_ACCESS_RIGHT_);

		product.UpdateSystemStatus();

		EXPECT_FALSE(gl_pFinnhubDataSource->IsUpdateCompanySymbolChange());
		EXPECT_FALSE(gl_systemConfiguration.IsPaidTypeFinnhubAccount());
		EXPECT_EQ(gl_systemMessage.InformationSize(), 1);
		EXPECT_EQ(gl_systemMessage.PopInformationMessage(), "Finnhub company symbol change updated");
		while (gl_systemMessage.StockMarketInformationSize() > 0) gl_systemMessage.PopStockMarketInformationMessage();

		if (wasPaid) gl_systemConfiguration.ChangeFinnhubAccountTypeToPaid();
		else gl_systemConfiguration.ChangeFinnhubAccountTypeToFree();
	}

	TEST_F(CProductFinnhubCompanySymbolChangeTest, TestUpdateSystemStatusIgnoresOtherStatus) {
		gl_pFinnhubDataSource->SetUpdateCompanySymbolChange(true);
		product.SetStatusCode(500);
		product.SetErrorCode(cpr::ErrorCode::OK);

		product.UpdateSystemStatus();

		EXPECT_TRUE(gl_pFinnhubDataSource->IsUpdateCompanySymbolChange());
		EXPECT_EQ(gl_systemMessage.InformationSize(), 0);
	}
} // namespace FireBirdTest
