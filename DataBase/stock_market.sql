-- MySQL dump 10.13  Distrib 8.0.45, for Win64 (x86_64)
--
-- Host: localhost    Database: stock_market
-- ------------------------------------------------------
-- Server version	9.7.4

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!50503 SET NAMES utf8 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;
SET @MYSQLDUMP_TEMP_LOG_BIN = @@SESSION.SQL_LOG_BIN;
SET @@SESSION.SQL_LOG_BIN= 0;

--
-- GTID state at the beginning of the backup 
--

SET @@GLOBAL.GTID_PURGED=/*!80000 '+'*/ 'f2306fa2-81e2-11f1-9e89-f02f7453a2c3:1-1457910';

--
-- Table structure for table `alpaca_stock_symbol`
--

DROP TABLE IF EXISTS `alpaca_stock_symbol`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `alpaca_stock_symbol` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Exchange` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL,
  `Name` varchar(1000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL,
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`)
) ENGINE=InnoDB AUTO_INCREMENT=15425 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `china_choice_stock`
--

DROP TABLE IF EXISTS `china_choice_stock`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `china_choice_stock` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(10) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `StockCode` (`Symbol`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `china_market_options`
--

DROP TABLE IF EXISTS `china_market_options`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `china_market_options` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `LastLoginDate` date NOT NULL DEFAULT '1990-01-01',
  `LastLoginTime` time NOT NULL DEFAULT '12:00:00',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`)
) ENGINE=InnoDB AUTO_INCREMENT=2 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `china_stock_dayline`
--

DROP TABLE IF EXISTS `china_stock_dayline`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `china_stock_dayline` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Date` int NOT NULL DEFAULT '19900101',
  `Exchange` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `LastClose` decimal(20,3) NOT NULL DEFAULT '0.000',
  `Open` decimal(20,3) NOT NULL DEFAULT '0.000',
  `High` decimal(20,3) NOT NULL DEFAULT '0.000',
  `Low` decimal(20,3) NOT NULL DEFAULT '0.000',
  `Close` decimal(20,3) NOT NULL DEFAULT '0.000',
  `Volume` decimal(28,0) NOT NULL DEFAULT '0',
  `Amount` decimal(30,0) NOT NULL DEFAULT '0',
  `Dividend` decimal(10,3) NOT NULL DEFAULT '0.000',
  `SplitFactor` decimal(10,3) NOT NULL DEFAULT '1.000',
  `UpAndDown` decimal(10,3) NOT NULL DEFAULT '0.000',
  `UpDownRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `ChangeHandRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `TotalValue` decimal(20,0) NOT NULL DEFAULT '0',
  `CurrentValue` decimal(20,0) NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `TIME` (`Date`,`UpDownRate`),
  KEY `STOCKCODE` (`Symbol`,`Date`),
  KEY `Day` (`Date`,`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=25284680 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `china_stock_profile`
--

DROP TABLE IF EXISTS `china_stock_profile`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `china_stock_profile` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Exchange` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Description` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(12) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `DisplaySymbol` varchar(12) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `UpdateDate` varchar(5000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '{}',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=5824 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `china_stock_symbol_section`
--

DROP TABLE IF EXISTS `china_stock_symbol_section`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `china_stock_symbol_section` (
  `ID` int NOT NULL,
  `Active` tinyint NOT NULL DEFAULT '0',
  `Market` int NOT NULL DEFAULT '0',
  `IndexNumber` int NOT NULL DEFAULT '0',
  `Comment` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `id_UNIQUE` (`ID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `data_source_configuration`
--

DROP TABLE IF EXISTS `data_source_configuration`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `data_source_configuration` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `name` varchar(100) NOT NULL DEFAULT ' ',
  `token_key` varchar(100) NOT NULL DEFAULT ' ',
  `inquiry_rate_per_hour` int NOT NULL DEFAULT '100',
  PRIMARY KEY (`ID`)
) ENGINE=InnoDB AUTO_INCREMENT=4 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_company_exective`
--

DROP TABLE IF EXISTS `finnhub_company_exective`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_company_exective` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `CompanySymbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Age` int NOT NULL DEFAULT '0',
  `Compensation` int NOT NULL DEFAULT '0',
  `Currency` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Name` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Position` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Sex` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Since` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`CompanySymbol`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_company_news`
--

DROP TABLE IF EXISTS `finnhub_company_news`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_company_news` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Category` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `DateTime` int NOT NULL DEFAULT '0',
  `Headline` varchar(800) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `NewsID` int NOT NULL DEFAULT '0',
  `Image` varchar(500) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `RelatedSymbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Source` varchar(500) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Summary` varchar(3000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `URL` varchar(500) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `DateTime` (`DateTime`),
  KEY `Symbol` (`Symbol`,`DateTime`)
) ENGINE=InnoDB AUTO_INCREMENT=386 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_country_list`
--

DROP TABLE IF EXISTS `finnhub_country_list`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_country_list` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Code2` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Code3` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `CodeNo` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Country` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Currency` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `CurrencyCode` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Code` (`Code2`) /*!80000 INVISIBLE */,
  KEY `CurrencyCode` (`CurrencyCode`)
) ENGINE=InnoDB AUTO_INCREMENT=1819 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_crypto_dayline`
--

DROP TABLE IF EXISTS `finnhub_crypto_dayline`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_crypto_dayline` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Date` int NOT NULL DEFAULT '19800101',
  `Exchange` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `LastClose` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Open` decimal(10,3) NOT NULL DEFAULT '0.000',
  `High` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Low` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Close` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Volume` decimal(18,0) NOT NULL DEFAULT '0',
  `Amount` decimal(20,0) NOT NULL DEFAULT '0',
  `Dividend` decimal(10,3) NOT NULL DEFAULT '0.000',
  `SplitFactor` decimal(10,5) NOT NULL DEFAULT '1.00000',
  `UpAndDown` decimal(10,3) NOT NULL DEFAULT '0.000',
  `UpDownRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `ChangeHandRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `TotalValue` decimal(20,0) NOT NULL DEFAULT '0',
  `CurrentValue` decimal(20,0) NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Symbol` (`Symbol`,`Date`) /*!80000 INVISIBLE */,
  KEY `Date` (`Symbol`,`Date`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_crypto_exchange`
--

DROP TABLE IF EXISTS `finnhub_crypto_exchange`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_crypto_exchange` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `code` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `mic` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `timezone` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `pre_market` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `post_market` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `hour` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `close_date` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `country` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `country_name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `source` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `Exchange` (`code`)
) ENGINE=InnoDB AUTO_INCREMENT=34 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_crypto_symbol`
--

DROP TABLE IF EXISTS `finnhub_crypto_symbol`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_crypto_symbol` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Description` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `DisplaySymbol` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Exchange` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `UpdateDate` varchar(5000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '{}',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`) /*!80000 INVISIBLE */,
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=408090 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_economic_calendar`
--

DROP TABLE IF EXISTS `finnhub_economic_calendar`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_economic_calendar` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Time` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '0',
  `Country` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Event` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Impact` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Actual` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Estimate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Prev` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Unit` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_forex_dayline`
--

DROP TABLE IF EXISTS `finnhub_forex_dayline`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_forex_dayline` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Date` int NOT NULL DEFAULT '19800101',
  `Exchange` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `LastClose` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Open` decimal(10,3) NOT NULL DEFAULT '0.000',
  `High` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Low` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Close` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Volume` decimal(18,0) NOT NULL DEFAULT '0',
  `Amount` decimal(20,0) NOT NULL DEFAULT '0',
  `Dividend` decimal(10,3) NOT NULL DEFAULT '0.000',
  `SplitFactor` decimal(10,3) NOT NULL DEFAULT '1.000',
  `UpAndDown` decimal(10,3) NOT NULL DEFAULT '0.000',
  `UpDownRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `ChangeHandRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `TotalValue` decimal(20,0) NOT NULL DEFAULT '0',
  `CurrentValue` decimal(20,0) NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Date` (`Date`),
  KEY `Symbol` (`Symbol`,`Date`) /*!80000 INVISIBLE */
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_forex_exchange`
--

DROP TABLE IF EXISTS `finnhub_forex_exchange`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_forex_exchange` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `code` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `mic` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `timezone` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `pre_market` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `hour` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `post_market` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `close_date` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `country` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `country_name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `source` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Exchange` (`code`)
) ENGINE=InnoDB AUTO_INCREMENT=12 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_forex_symbol`
--

DROP TABLE IF EXISTS `finnhub_forex_symbol`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_forex_symbol` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Description` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `DisplaySymbol` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Exchange` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `UpdateDate` varchar(5000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '{}',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=1436 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_insider_sentiment`
--

DROP TABLE IF EXISTS `finnhub_insider_sentiment`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_insider_sentiment` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '0',
  `Change` int NOT NULL DEFAULT '0',
  `mspr` double NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=271630 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_insider_transaction`
--

DROP TABLE IF EXISTS `finnhub_insider_transaction`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_insider_transaction` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '‘ ’',
  `PersonName` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '‘ ’',
  `Share` decimal(20,0) NOT NULL DEFAULT '0',
  `ShareChange` decimal(20,0) NOT NULL DEFAULT '0',
  `FilingDate` int NOT NULL DEFAULT '0',
  `TransactionDate` int NOT NULL DEFAULT '0',
  `TransactionCode` varchar(5) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '‘ ’',
  `TransactionPrice` double NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`,`TransactionDate`) /*!80000 INVISIBLE */,
  KEY `TransactionDate` (`TransactionDate`) /*!80000 INVISIBLE */,
  KEY `Peoson` (`PersonName`) /*!80000 INVISIBLE */,
  KEY `TransactionCode` (`TransactionCode`)
) ENGINE=InnoDB AUTO_INCREMENT=5681 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_stock_dayline`
--

DROP TABLE IF EXISTS `finnhub_stock_dayline`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_stock_dayline` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Date` int NOT NULL DEFAULT '19800101',
  `Exchange` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `LastClose` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Open` decimal(10,3) NOT NULL DEFAULT '0.000',
  `High` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Low` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Close` decimal(10,3) NOT NULL DEFAULT '0.000',
  `Volume` decimal(18,0) NOT NULL DEFAULT '0',
  `Amount` decimal(20,0) NOT NULL DEFAULT '0',
  `Dividend` decimal(10,3) NOT NULL DEFAULT '0.000',
  `SplitFactor` decimal(10,3) NOT NULL DEFAULT '1.000',
  `UpAndDown` decimal(10,3) NOT NULL DEFAULT '0.000',
  `UpDownRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `ChangeHandRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `TotalValue` decimal(20,0) NOT NULL DEFAULT '0',
  `CurrentValue` decimal(20,0) NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Date` (`Date`,`Symbol`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_stock_estimates_eps_surprise`
--

DROP TABLE IF EXISTS `finnhub_stock_estimates_eps_surprise`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_stock_estimates_eps_surprise` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '0',
  `Actual` double NOT NULL DEFAULT '0',
  `Estimate` double NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Symbol` (`Symbol`),
  KEY `Date` (`Date`)
) ENGINE=InnoDB AUTO_INCREMENT=171384 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_stock_exchange`
--

DROP TABLE IF EXISTS `finnhub_stock_exchange`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_stock_exchange` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `code` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `mic` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `timezone` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `pre_market` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `hour` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `post_market` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `close_date` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `country` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `country_name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `source` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`)
) ENGINE=InnoDB AUTO_INCREMENT=82 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_stock_profile`
--

DROP TABLE IF EXISTS `finnhub_stock_profile`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_stock_profile` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Exchange` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT 'US',
  `Description` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `DisplaySymbol` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Type` varchar(25) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Mic` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Figi` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Currency` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Address` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `City` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Country` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `cusip` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `sedol` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `EmployeeTotal` int NOT NULL DEFAULT '0',
  `ggroup` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `gind` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `gsector` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `gsubind` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `IPODate` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `isin` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `MarketCapitalization` decimal(25,6) NOT NULL DEFAULT '0.000000',
  `naics` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `naicsNationalIndustry` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `naicsSector` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `naicsSubsector` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Name` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Phone` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `ShareOutstanding` decimal(20,6) NOT NULL DEFAULT '0.000000',
  `state` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Ticker` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `WebURL` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Logo` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `FinnhubIndustry` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Peer` varchar(1000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '{}',
  `UpdateDate` varchar(4000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '{}',
  PRIMARY KEY (`ID`),
  KEY `symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=34590 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `finnhub_stock_sec_filings`
--

DROP TABLE IF EXISTS `finnhub_stock_sec_filings`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `finnhub_stock_sec_filings` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `accessNumber` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `cik` int NOT NULL DEFAULT '0',
  `form` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `acceptedDate` int NOT NULL DEFAULT '0',
  `filedDate` int NOT NULL DEFAULT '0',
  `filingURL` varchar(400) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `reportURL` varchar(400) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `symbol` (`symbol`,`accessNumber`) /*!80000 INVISIBLE */
) ENGINE=InnoDB AUTO_INCREMENT=2208794 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `index_nasdaq100`
--

DROP TABLE IF EXISTS `index_nasdaq100`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `index_nasdaq100` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `ExpiredDate` int NOT NULL DEFAULT '20990101',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=79899 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `index_nasdaq100_200ma_updown_rate`
--

DROP TABLE IF EXISTS `index_nasdaq100_200ma_updown_rate`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `index_nasdaq100_200ma_updown_rate` (
  `Date` int NOT NULL DEFAULT '0',
  `Rate` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`Date`),
  KEY `Date` (`Date`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `naics_industry`
--

DROP TABLE IF EXISTS `naics_industry`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `naics_industry` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Naics` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `NationalIndustry` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Sector` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `SubSector` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `NAICS` (`Naics`) /*!80000 INVISIBLE */,
  KEY `Industry` (`NationalIndustry`,`Sector`,`SubSector`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='NAICS行业标准';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `sic_industry`
--

DROP TABLE IF EXISTS `sic_industry`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `sic_industry` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Code` int NOT NULL DEFAULT '0',
  `Industry` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Sector` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `SICCode` (`Code`) /*!80000 INVISIBLE */,
  KEY `Industry` (`Industry`,`Sector`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='SIC行业标准';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `stock_splits`
--

DROP TABLE IF EXISTS `stock_splits`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `stock_splits` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '19800101',
  `SplitFactor` decimal(10,5) NOT NULL DEFAULT '1.00000',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`,`Date`) /*!80000 INVISIBLE */,
  KEY `Date` (`Date`,`Symbol`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_company_financial_state`
--

DROP TABLE IF EXISTS `tiingo_company_financial_state`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_company_financial_state` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Exchange` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `YearQuarter` int NOT NULL DEFAULT '0',
  `accoci` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `acctPay` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `acctRec` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `assetsCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `assetsNonCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `assetTurnover` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `bookVal` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `businessAcqDisposals` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `bvps` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `capex` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `cashAndEq` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `consolidatedIncome` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `costRev` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `currentRatio` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `debt` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `debtCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `debtEquity` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `debtNonCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `deferredRev` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `depamor` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `deposits` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ebit` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ebitda` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ebt` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `enterpriseVal` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `eps` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `epsDil` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `epsQoQ` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `equity` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `freeCashFlow` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `fxRate` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `grossMargin` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `grossProfit` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `intangibles` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `intexp` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `inventory` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `investments` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `investmentsAcqDisposals` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `investmentsCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `investmentsNonCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `issrepayDebt` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `issrepayEquity` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `liabilitiesCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `liabilitiesNonCurrent` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `longTermDebtEquity` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `marketCap` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ncf` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ncff` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ncfi` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ncfo` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ncfx` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `netinc` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `netIncComStock` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `netIncDiscOps` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `netMargin` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `nonControllingInterests` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `opex` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `opinc` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `opMargin` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `payDiv` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `pbRatio` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `peRatio` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `piotroskiFScore` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `ppeq` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `prefDVDs` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `profitMargin` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `retainedEarnings` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `revenue` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `revenueQoQ` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `rnd` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `roa` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `roe` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `rps` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `sbcomp` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `sga` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `shareFactor` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `sharesBasic` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `shareswa` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `shareswaDil` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `taxAssets` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `taxExp` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `taxLiabilities` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `totalAssets` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `totalLiabilities` decimal(30,5) NOT NULL DEFAULT '0.00000',
  `trailingPEG1Y` decimal(30,5) NOT NULL DEFAULT '0.00000',
  PRIMARY KEY (`ID`),
  KEY `symbol` (`Symbol`,`YearQuarter`),
  KEY `exchange` (`Exchange`,`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=191552 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_crypto_symbol`
--

DROP TABLE IF EXISTS `tiingo_crypto_symbol`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_crypto_symbol` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ' COMMENT 'Ticker = BaseCurrency + QuoteCurrency',
  `BaseCurrency` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `QuoteCurrency` varchar(20) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Description` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `UpdateDate` varchar(5000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `ID` (`ID`) /*!80000 INVISIBLE */,
  KEY `BaseCurrency` (`BaseCurrency`) /*!80000 INVISIBLE */,
  KEY `QuoteCurrency` (`QuoteCurrency`) /*!80000 INVISIBLE */,
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=9036 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci COMMENT='tiingo crypto代码';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_fundamental_definitions`
--

DROP TABLE IF EXISTS `tiingo_fundamental_definitions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_fundamental_definitions` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `dataCode` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `name` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `description` varchar(4000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `statementType` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `units` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `dataCode` (`dataCode`,`statementType`),
  KEY `name` (`name`,`statementType`),
  KEY `statementType` (`statementType`,`dataCode`)
) ENGINE=InnoDB AUTO_INCREMENT=86 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_industry`
--

DROP TABLE IF EXISTS `tiingo_industry`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_industry` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Industry` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Sector` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `Industry` (`Industry`,`Sector`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_market_news`
--

DROP TABLE IF EXISTS `tiingo_market_news`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_market_news` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `ids` int NOT NULL DEFAULT '0',
  `source` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `description` varchar(500) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `url` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `tags` varchar(400) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `tickers` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `title` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `crawlDate` datetime NOT NULL,
  `publishedDate` datetime NOT NULL,
  PRIMARY KEY (`ID`),
  KEY `ID` (`ID`) /*!80000 INVISIBLE */,
  KEY `ticker` (`tickers`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_52week_high`
--

DROP TABLE IF EXISTS `tiingo_stock_52week_high`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_52week_high` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Exchange` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`,`Date`)
) ENGINE=InnoDB AUTO_INCREMENT=7494128 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_52week_low`
--

DROP TABLE IF EXISTS `tiingo_stock_52week_low`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_52week_low` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Exchange` varchar(50) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`,`Date`) /*!80000 INVISIBLE */
) ENGINE=InnoDB AUTO_INCREMENT=5343811 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_5years_low_70percent`
--

DROP TABLE IF EXISTS `tiingo_stock_5years_low_70percent`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_5years_low_70percent` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '19700101',
  `MarketCapitalization` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `date` (`Date`) USING BTREE,
  KEY `symbol` (`Symbol`) USING BTREE,
  KEY `MarketCapitalization_IDX` (`MarketCapitalization`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=1469 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_5years_low_80percent`
--

DROP TABLE IF EXISTS `tiingo_stock_5years_low_80percent`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_5years_low_80percent` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '19700101',
  `MarketCapitalization` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `symbol` (`Symbol`) USING BTREE,
  KEY `date` (`Date`) USING BTREE,
  KEY `MarketCapitalization_IDX` (`MarketCapitalization`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=1567 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_5years_low_90percent`
--

DROP TABLE IF EXISTS `tiingo_stock_5years_low_90percent`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_5years_low_90percent` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '19700101',
  `MarketCapitalization` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `date` (`Date`) USING BTREE,
  KEY `symbol` (`Symbol`) USING BTREE,
  KEY `MarketCapitalization_IDX` (`MarketCapitalization`) USING BTREE
) ENGINE=InnoDB AUTO_INCREMENT=4504 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_current_trace`
--

DROP TABLE IF EXISTS `tiingo_stock_current_trace`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_current_trace` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '19700101',
  `SICCode` int NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  KEY `symbol` (`Symbol`,`Date`),
  KEY `Date` (`Date`,`Symbol`),
  KEY `SICCode` (`SICCode`,`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=111154 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_dayline`
--

DROP TABLE IF EXISTS `tiingo_stock_dayline`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_dayline` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Date` int NOT NULL DEFAULT '19800101',
  `Exchange` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `LastClose` decimal(17,6) NOT NULL DEFAULT '0.000000',
  `Open` decimal(17,6) NOT NULL DEFAULT '0.000000',
  `High` decimal(17,6) NOT NULL DEFAULT '0.000000',
  `Low` decimal(17,6) NOT NULL DEFAULT '0.000000',
  `Close` decimal(17,6) NOT NULL DEFAULT '0.000000',
  `Volume` decimal(20,0) NOT NULL DEFAULT '0',
  `Amount` decimal(25,0) NOT NULL DEFAULT '0',
  `Dividend` decimal(10,3) NOT NULL DEFAULT '0.000',
  `SplitFactor` decimal(10,5) NOT NULL DEFAULT '1.00000',
  `UpAndDown` decimal(10,3) NOT NULL DEFAULT '0.000',
  `UpDownRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `ChangeHandRate` decimal(10,3) NOT NULL DEFAULT '0.000',
  `TotalValue` decimal(20,0) NOT NULL DEFAULT '0',
  `CurrentValue` decimal(20,0) NOT NULL DEFAULT '0',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`),
  KEY `Symbol` (`Symbol`,`Date`),
  KEY `Date` (`Date`,`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=50761077 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_delisted_symbol`
--

DROP TABLE IF EXISTS `tiingo_stock_delisted_symbol`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_delisted_symbol` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '19700101',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`,`Date`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_new_symbol`
--

DROP TABLE IF EXISTS `tiingo_stock_new_symbol`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_new_symbol` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Date` int NOT NULL DEFAULT '19700101',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`,`Date`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `tiingo_stock_profile`
--

DROP TABLE IF EXISTS `tiingo_stock_profile`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `tiingo_stock_profile` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Exchange` varchar(25) NOT NULL DEFAULT ' ',
  `AssetType` varchar(25) NOT NULL DEFAULT ' ',
  `TiingoPermaTicker` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Symbol` varchar(12) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Name` varchar(200) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `IsActive` tinyint NOT NULL DEFAULT '1',
  `IsADR` tinyint NOT NULL DEFAULT '0',
  `TiingoIndustry` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `TiingoSector` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `SICCode` int NOT NULL DEFAULT '0',
  `SICIndustry` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `SICSector` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `ReportingCurrency` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `Location` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `CompanyWebSite` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `SECFilingWebSite` varchar(150) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `UpdateDate` varchar(5000) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT '{}',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=50892 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `world_choice_crypto`
--

DROP TABLE IF EXISTS `world_choice_crypto`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `world_choice_crypto` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=13 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `world_choice_forex`
--

DROP TABLE IF EXISTS `world_choice_forex`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `world_choice_forex` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=11 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `world_choice_stock`
--

DROP TABLE IF EXISTS `world_choice_stock`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `world_choice_stock` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `Symbol` varchar(45) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  PRIMARY KEY (`ID`),
  KEY `Symbol` (`Symbol`)
) ENGINE=InnoDB AUTO_INCREMENT=75 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Table structure for table `world_market_option`
--

DROP TABLE IF EXISTS `world_market_option`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `world_market_option` (
  `ID` int NOT NULL AUTO_INCREMENT,
  `FinnhubToken` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `FinnhubMaxPerHour` int NOT NULL DEFAULT '3000',
  `TiingoToken` varchar(100) CHARACTER SET utf8mb4 COLLATE utf8mb4_0900_ai_ci NOT NULL DEFAULT ' ',
  `TiingoMaxPerHour` int NOT NULL DEFAULT '450',
  PRIMARY KEY (`ID`),
  UNIQUE KEY `ID_UNIQUE` (`ID`)
) ENGINE=InnoDB AUTO_INCREMENT=6 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_0900_ai_ci;
/*!40101 SET character_set_client = @saved_cs_client */;
SET @@SESSION.SQL_LOG_BIN = @MYSQLDUMP_TEMP_LOG_BIN;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-12-19 22:54:21
