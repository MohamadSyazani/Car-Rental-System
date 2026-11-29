-- phpMyAdmin SQL Dump
-- version 5.2.1
-- https://www.phpmyadmin.net/
--
-- Host: 127.0.0.1
-- Generation Time: Jan 21, 2026 at 03:02 PM
-- Server version: 10.4.32-MariaDB
-- PHP Version: 8.2.12

SET SQL_MODE = "NO_AUTO_VALUE_ON_ZERO";
START TRANSACTION;
SET time_zone = "+00:00";


/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!40101 SET NAMES utf8mb4 */;

--
-- Database: `carrental`
--

-- --------------------------------------------------------

--
-- Table structure for table `administrators`
--

CREATE TABLE `administrators` (
  `Administrator_ID` varchar(5) NOT NULL,
  `Username` varchar(100) NOT NULL,
  `Password` varchar(255) NOT NULL,
  `Role` varchar(50) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

--
-- Dumping data for table `administrators`
--

INSERT INTO `administrators` (`Administrator_ID`, `Username`, `Password`, `Role`) VALUES
('M01', 'Syaz', 'abc123', 'Manager'),
('M02', 'Faris', 'FarisHensem123_', 'Manager'),
('M03', 'Muhammad', 'MadRempit1!', 'Manager'),
('M04', 'Ahmad Bukhari', 'AhmadBukhari21!', 'Manager'),
('S01', 'Syazani', 'abc123', 'Staff'),
('S02', 'Jemah', 'abc123', 'Staff'),
('S03', 'Adam', 'AdamKapcai123_', 'Staff'),
('S04', 'Amir', 'AmirKapcai1_', 'Staff');

-- --------------------------------------------------------

--
-- Table structure for table `car`
--

CREATE TABLE `car` (
  `Car_ID` varchar(15) NOT NULL,
  `Model` varchar(100) NOT NULL,
  `PlateNumber` varchar(10) NOT NULL,
  `Status` varchar(20) NOT NULL,
  `PricePerDay` decimal(10,2) NOT NULL,
  `isDeleted` tinyint(1) DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

--
-- Dumping data for table `car`
--

INSERT INTO `car` (`Car_ID`, `Model`, `PlateNumber`, `Status`, `PricePerDay`, `isDeleted`) VALUES
('CR001', 'Waja', 'MAT 8685', 'Available', 55.00, 0),
('CR003', 'Mazda', 'JYF 3274', 'Available', 76.00, 0),
('CR004', 'Honda Civic', 'JJJ 6677', 'Available', 78.00, 0),
('CR006', 'Bezza', 'MAN 5324', 'Available', 57.00, 0),
('CR008', 'Proton Saga', 'YOU 1346', 'Available', 53.00, 0),
('CR009', 'Proton Saga', 'HAH 5576', 'Unavailable', 97.00, 1),
('CR010', 'Proton X70', 'SCR 7019', 'Available', 68.00, 0),
('CR011', 'Hilux', 'UTEM 1987', 'Available', 76.00, 0);

-- --------------------------------------------------------

--
-- Table structure for table `customer`
--

CREATE TABLE `customer` (
  `Customer_ID` varchar(10) NOT NULL,
  `Administrator_ID` varchar(10) DEFAULT NULL,
  `Name` varchar(100) NOT NULL,
  `Password` varchar(100) NOT NULL,
  `ContactNumber` varchar(11) NOT NULL,
  `LicenseDetails` varchar(200) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

--
-- Dumping data for table `customer`
--

INSERT INTO `customer` (`Customer_ID`, `Administrator_ID`, `Name`, `Password`, `ContactNumber`, `LicenseDetails`) VALUES
('CU001', 'S01', 'Syazani', 'abc123', '0195240145', 'A00000005'),
('CU002', 'S02', 'Syaz', 'abc123', '0198765432', 'A00000004'),
('CU003', 'S03', 'Hakim', 'HakimBusuk1_', '0197460995', 'A00000002'),
('CU004', 'S04', 'Fuad', 'FuadKaya9?', '0177471735', 'A12345678'),
('CU005', 'S01', 'Hidayati', 'Hidayati97_', '0196763421', 'A00000010');

-- --------------------------------------------------------

--
-- Table structure for table `maintenance`
--

CREATE TABLE `maintenance` (
  `Maintenance_ID` varchar(10) NOT NULL,
  `Car_ID` varchar(10) NOT NULL,
  `ServiceDate` date NOT NULL,
  `Description` varchar(200) NOT NULL,
  `Cost` decimal(10,2) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

--
-- Dumping data for table `maintenance`
--

INSERT INTO `maintenance` (`Maintenance_ID`, `Car_ID`, `ServiceDate`, `Description`, `Cost`) VALUES
('V001', 'CR006', '2025-02-10', 'Tukar Tayar Depan', 300.00),
('V003', 'CR006', '2025-11-09', 'Tayar Tercabut', 444.00),
('V004', 'CR001', '2025-01-15', 'Servis Minyak Hitam', 150.00),
('V005', 'CR001', '2025-12-31', 'Kereta Berasap', 532.00),
('V006', 'CR010', '2025-07-15', 'Servis Berkala 10k KM', 450.00),
('V007', 'CR004', '2026-01-15', 'Servis Minyak Hitam', 290.00),
('V008', 'CR010', '2026-01-01', 'Tayar Botak', 400.00),
('V009', 'CR006', '2026-01-13', 'Tayar Pancit', 137.00);

-- --------------------------------------------------------

--
-- Table structure for table `payment`
--

CREATE TABLE `payment` (
  `Payment_ID` varchar(10) NOT NULL,
  `Rental_ID` varchar(10) NOT NULL,
  `PaymentDate` date NOT NULL,
  `Amount` decimal(10,2) NOT NULL,
  `PaymentReferences` varchar(50) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

--
-- Dumping data for table `payment`
--

INSERT INTO `payment` (`Payment_ID`, `Rental_ID`, `PaymentDate`, `Amount`, `PaymentReferences`) VALUES
('P001', 'R001', '2025-01-06', 110.00, '164829304155 (Maybank)'),
('P002', 'R002', '2025-01-13', 228.00, '706543210988 (CIMB)'),
('P003', 'R003', '2025-01-21', 55.00, '100234567891 (Bank Islam)'),
('P004', 'R004', '2025-01-29', 152.00, '121234345656 (BSN)'),
('P005', 'R006', '2025-02-16', 136.00, '141098765432 (RHB Bank)'),
('P006', 'R007', '2025-02-23', 272.00, '164829304156 (Maybank)'),
('P007', 'R008', '2025-03-03', 114.00, '706543210989 (CIMB)'),
('P008', 'R009', '2025-03-11', 234.00, '800123456780 (Public Bank)'),
('P009', 'R010', '2025-03-19', 57.00, '164829304157 (Maybank)'),
('P010', 'R011', '2025-03-26', 156.00, '100234567892 (Bank Islam)'),
('P011', 'R013', '2025-04-16', 159.00, '121234345657 (BSN)'),
('P012', 'R014', '2025-04-23', 265.00, '164829304158 (Maybank)'),
('P013', 'R015', '2025-05-03', 110.00, '706543210990 (CIMB)'),
('P014', 'R016', '2025-05-11', 68.00, '141098765433 (RHB Bank)'),
('P015', 'R017', '2025-05-19', 228.00, '164829304159 (Maybank)'),
('P016', 'R018', '2025-05-26', 114.00, '800123456781 (Public Bank)'),
('P017', 'R020', '2025-06-16', 110.00, '706543210991 (CIMB)'),
('P018', 'R021', '2025-06-26', 136.00, '100234567893 (Bank Islam)'),
('P019', 'R022', '2025-07-02', 152.00, '121234345658 (BSN)'),
('P020', 'R023', '2025-07-11', 304.00, '164829304160 (Maybank)'),
('P022', 'R025', '2025-07-29', 228.00, '706543210992 (CIMB)'),
('P023', 'R027', '2025-08-16', 212.00, '164829304161 (Maybank)'),
('P024', 'R028', '2025-08-26', 110.00, '800123456782 (Public Bank)'),
('P025', 'R029', '2025-09-03', 234.00, '100234567894 (Bank Islam)'),
('P027', 'R031', '2025-09-19', 390.00, '164829304162 (Maybank)'),
('P028', 'R032', '2025-09-27', 78.00, '141098765435 (RHB Bank)'),
('P029', 'R034', '2025-10-16', 171.00, '706543210993 (CIMB)'),
('P030', 'R035', '2025-10-26', 110.00, '164829304163 (Maybank)'),
('P031', 'R036', '2025-11-03', 114.00, '100234567895 (Bank Islam)'),
('P032', 'R037', '2025-11-11', 228.00, '121234345660 (BSN)'),
('P033', 'R038', '2025-11-19', 57.00, '800123456783 (Public Bank)'),
('P034', 'R039', '2025-11-27', 171.00, '164829304164 (Maybank)'),
('P035', 'R041', '2025-12-13', 228.00, '706543210994 (CIMB)'),
('P036', 'R042', '2025-12-21', 136.00, '141098765436 (RHB Bank)'),
('P037', 'R043', '2025-12-29', 304.00, '100234567896 (Bank Islam)'),
('P038', 'R044', '2026-01-06', 234.00, '121234345661 (BSN)'),
('P039', 'R045', '2026-01-13', 110.00, '164829304165 (Maybank)'),
('P040', 'R046', '2026-01-21', 156.00, '706543210995 (CIMB)'),
('P041', 'R047', '2026-01-27', 165.00, '141098765437 (RHB Bank)'),
('P042', 'R048', '2026-01-12', 380.00, '164829304166 (Maybank)'),
('P043', 'R050', '2026-01-13', 340.00, '100234567897 (Bank Islam)'),
('P044', 'R051', '2026-01-13', 171.00, '100234567898 (Bank Islam)'),
('P045', 'R049', '2026-01-14', 304.00, '121234345656 (BSN)'),
('P046', 'R052', '2026-01-14', 228.00, '152696845523 (Maybank)');

-- --------------------------------------------------------

--
-- Table structure for table `rental`
--

CREATE TABLE `rental` (
  `Rental_ID` varchar(10) NOT NULL,
  `Customer_ID` varchar(10) NOT NULL,
  `Car_ID` varchar(10) NOT NULL,
  `PickupDate` date NOT NULL,
  `DurationDays` int(11) NOT NULL,
  `TotalCharge` decimal(10,2) NOT NULL,
  `RentalStatus` varchar(50) NOT NULL,
  `PendingRental` varchar(50) DEFAULT NULL,
  `isDeleted` tinyint(1) DEFAULT 0
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_general_ci;

--
-- Dumping data for table `rental`
--

INSERT INTO `rental` (`Rental_ID`, `Customer_ID`, `Car_ID`, `PickupDate`, `DurationDays`, `TotalCharge`, `RentalStatus`, `PendingRental`, `isDeleted`) VALUES
('R001', 'CU003', 'CR001', '2025-01-06', 2, 110.00, 'Completed', '0', 0),
('R002', 'CU004', 'CR003', '2025-01-12', 3, 228.00, 'Completed', '0', 0),
('R003', 'CU003', 'CR001', '2025-01-20', 1, 55.00, 'Completed', '0', 0),
('R004', 'CU004', 'CR003', '2025-01-28', 2, 152.00, 'Completed', '0', 0),
('R005', 'CU003', 'CR010', '2025-02-05', 3, 0.00, 'Cancelled', '0', 0),
('R006', 'CU004', 'CR010', '2025-02-15', 2, 136.00, 'Completed', '0', 0),
('R007', 'CU003', 'CR010', '2025-02-22', 4, 272.00, 'Completed', '0', 0),
('R008', 'CU004', 'CR006', '2025-03-02', 2, 114.00, 'Completed', '0', 0),
('R009', 'CU003', 'CR004', '2025-03-10', 3, 234.00, 'Completed', '0', 0),
('R010', 'CU004', 'CR006', '2025-03-18', 1, 57.00, 'Completed', '0', 0),
('R011', 'CU003', 'CR004', '2025-03-25', 2, 156.00, 'Completed', '0', 0),
('R012', 'CU004', 'CR008', '2025-04-05', 2, 0.00, 'Cancelled', '0', 0),
('R013', 'CU003', 'CR008', '2025-04-15', 3, 159.00, 'Completed', '0', 1),
('R014', 'CU004', 'CR008', '2025-04-22', 5, 265.00, 'Completed', '0', 0),
('R015', 'CU003', 'CR001', '2025-05-02', 2, 110.00, 'Completed', '0', 0),
('R016', 'CU004', 'CR010', '2025-05-10', 1, 68.00, 'Completed', '0', 0),
('R017', 'CU003', 'CR003', '2025-05-18', 3, 228.00, 'Completed', '0', 0),
('R018', 'CU004', 'CR006', '2025-05-25', 2, 114.00, 'Completed', '0', 0),
('R019', 'CU003', 'CR004', '2025-06-08', 3, 0.00, 'Cancelled', '0', 0),
('R020', 'CU004', 'CR001', '2025-06-15', 2, 110.00, 'Completed', '0', 0),
('R021', 'CU003', 'CR010', '2025-06-25', 2, 136.00, 'Completed', '0', 0),
('R022', 'CU004', 'CR003', '2025-07-01', 2, 152.00, 'Completed', '0', 0),
('R023', 'CU003', 'CR003', '2025-07-10', 4, 304.00, 'Completed', '0', 0),
('R024', 'CU004', 'CR003', '2025-07-20', 1, 76.00, 'Completed', '0', 0),
('R025', 'CU003', 'CR003', '2025-07-28', 3, 228.00, 'Completed', '0', 0),
('R026', 'CU004', 'CR006', '2025-08-05', 2, 0.00, 'Cancelled', '0', 0),
('R027', 'CU003', 'CR008', '2025-08-15', 4, 212.00, 'Completed', '0', 0),
('R028', 'CU004', 'CR001', '2025-08-25', 2, 110.00, 'Completed', '0', 0),
('R029', 'CU003', 'CR004', '2025-09-02', 3, 234.00, 'Completed', '0', 0),
('R030', 'CU004', 'CR004', '2025-09-10', 2, 156.00, 'Completed', '0', 0),
('R031', 'CU003', 'CR004', '2025-09-18', 5, 390.00, 'Completed', '0', 0),
('R032', 'CU004', 'CR004', '2025-09-26', 1, 78.00, 'Completed', '0', 0),
('R033', 'CU003', 'CR010', '2025-10-05', 2, 0.00, 'Cancelled', '0', 0),
('R034', 'CU004', 'CR006', '2025-10-15', 3, 171.00, 'Completed', '0', 0),
('R035', 'CU003', 'CR001', '2025-10-25', 2, 110.00, 'Completed', '0', 0),
('R036', 'CU004', 'CR006', '2025-11-02', 2, 114.00, 'Completed', '0', 0),
('R037', 'CU003', 'CR006', '2025-11-10', 4, 228.00, 'Completed', '0', 0),
('R038', 'CU004', 'CR006', '2025-11-18', 1, 57.00, 'Completed', '0', 0),
('R039', 'CU003', 'CR006', '2025-11-26', 3, 171.00, 'Completed', '0', 0),
('R040', 'CU004', 'CR010', '2025-12-05', 2, 0.00, 'Cancelled', '0', 0),
('R041', 'CU003', 'CR003', '2025-12-12', 3, 228.00, 'Completed', '0', 0),
('R042', 'CU004', 'CR010', '2025-12-20', 2, 136.00, 'Completed', '0', 0),
('R043', 'CU003', 'CR003', '2025-12-28', 4, 304.00, 'Completed', '0', 0),
('R044', 'CU004', 'CR004', '2026-01-05', 3, 234.00, 'Completed', '0', 0),
('R045', 'CU003', 'CR001', '2026-01-12', 2, 110.00, 'Completed', '0', 0),
('R046', 'CU004', 'CR004', '2026-01-20', 2, 156.00, 'Completed', '0', 0),
('R047', 'CU003', 'CR001', '2026-01-26', 3, 165.00, 'Completed', '0', 0),
('R048', 'CU001', 'CR011', '2025-06-09', 5, 380.00, 'Completed', '0', 0),
('R049', 'CU003', 'CR011', '2026-11-01', 4, 304.00, 'Confirmed', '0', 0),
('R050', 'CU003', 'CR010', '2026-01-13', 5, 340.00, 'Completed', '0', 0),
('R051', 'CU003', 'CR006', '2026-01-13', 3, 171.00, 'Completed', '0', 0),
('R052', 'CU001', 'CR011', '2026-01-14', 3, 228.00, 'Completed', '0', 0);

--
-- Indexes for dumped tables
--

--
-- Indexes for table `administrators`
--
ALTER TABLE `administrators`
  ADD PRIMARY KEY (`Administrator_ID`);

--
-- Indexes for table `car`
--
ALTER TABLE `car`
  ADD PRIMARY KEY (`Car_ID`);

--
-- Indexes for table `customer`
--
ALTER TABLE `customer`
  ADD PRIMARY KEY (`Customer_ID`),
  ADD KEY `Administrator_ID` (`Administrator_ID`);

--
-- Indexes for table `maintenance`
--
ALTER TABLE `maintenance`
  ADD PRIMARY KEY (`Maintenance_ID`),
  ADD KEY `Car_ID` (`Car_ID`);

--
-- Indexes for table `payment`
--
ALTER TABLE `payment`
  ADD PRIMARY KEY (`Payment_ID`),
  ADD KEY `Rental_ID` (`Rental_ID`);

--
-- Indexes for table `rental`
--
ALTER TABLE `rental`
  ADD PRIMARY KEY (`Rental_ID`),
  ADD KEY `Customer_ID` (`Customer_ID`),
  ADD KEY `Car_ID` (`Car_ID`);

--
-- Constraints for dumped tables
--

--
-- Constraints for table `customer`
--
ALTER TABLE `customer`
  ADD CONSTRAINT `customer_ibfk_1` FOREIGN KEY (`Administrator_ID`) REFERENCES `administrators` (`Administrator_ID`);

--
-- Constraints for table `maintenance`
--
ALTER TABLE `maintenance`
  ADD CONSTRAINT `maintenance_ibfk_1` FOREIGN KEY (`Car_ID`) REFERENCES `car` (`Car_ID`);

--
-- Constraints for table `payment`
--
ALTER TABLE `payment`
  ADD CONSTRAINT `payment_ibfk_1` FOREIGN KEY (`Rental_ID`) REFERENCES `rental` (`Rental_ID`);

--
-- Constraints for table `rental`
--
ALTER TABLE `rental`
  ADD CONSTRAINT `rental_ibfk_1` FOREIGN KEY (`Customer_ID`) REFERENCES `customer` (`Customer_ID`),
  ADD CONSTRAINT `rental_ibfk_2` FOREIGN KEY (`Car_ID`) REFERENCES `car` (`Car_ID`);
COMMIT;

/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
