# Electricity Bill Management System

Menu-driven console application in C Programming (U25RCSG01) - KPR Institute of Engineering and Technology.

## Problem
Manual registers and hand calculations make billing slow and error-prone. Searching paper records takes time, and slab-wise charges, fixed charges and tax are easily miscalculated.

## Solution
A C program that stores consumer records in memory and in a local data file, applies slab tariff automatically and validates every input.

## Features
- Add Consumer
- Display All Consumers
- Search Consumer by Number or Name
- Update Consumer
- Delete Consumer
- Calculate Bill - itemised bill
- Billing Summary
- Save Records - permanent storage in consumers.dat

## How Bill is Calculated
- Slab 1: 0-100 units @ Rs 1.50
- Slab 2: 101-200 units @ Rs 2.50
- Slab 3: 201-500 units @ Rs 4.00
- Slab 4: Above 500 @ Rs 6.00
- Fixed Charge: Rs 50.00
- Tax: 5%
- NOTE: Tariff values are illustrative only, not official rates.

## C Concepts Used
Input/Output, Operators, Decisions, Loops, Arrays, Strings, Functions + Recursion (slab_charge), Pointers + Pointer Arithmetic, Dynamic Memory (realloc), Structures + Unions, Storage Classes, File Handling

## How to Run
gcc -std=c11 -Wall -Wextra -pedantic electricity_bill_management.c -o electricity_bill_management
./electricity_bill_management

Data file consumers.dat is created automatically.

## Future Scope
Login roles, SQLite DB, Monthly readings, Domestic/Commercial tariffs, Payment status + receipts, CSV export, Smart meter + SMS notification, GUI

## Team
College Mini Project - Team of 5
