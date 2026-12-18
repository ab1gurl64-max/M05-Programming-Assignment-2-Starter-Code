/* Program name: 
*  Author: Abigail Huijon
*  Date last updated: 12/10/2026
* Purpose: Database management system for the Sakila database. This program allows users to view rental information for a specific customer and view detailed customer information. It connects to the SQLite database, retrieves data using SQL queries, and displays the results in a user-friendly format.
*/

#include "sqlite3.h"
#include <iostream>
#include <string>
#include <iomanip>
#include <climits>
#include <vector>


using namespace std;

void printMainMenu();
void viewRental(sqlite3 *);
void viewCustomer(sqlite3 *);
int mainMenu();
void printCustomerPage(sqlite3_stmt *, int, int);
void printRentalPage(sqlite3_stmt *, int, int);
void addRental(sqlite3 *);
	
int main()
{
	int choice;

	sqlite3 *mydb; //handle for the database connection

	int rc; 

	rc = sqlite3_open("sakila.db", &mydb); //open the database connection to the sakila.db file
	
	//check if the database connection was successful
	if (rc != SQLITE_OK)
	{
		cout << "Cannot open database: " << sqlite3_errmsg(mydb) << endl;
		sqlite3_close(mydb);
		return 1;
	}
	else {
		cout << "Successfully opened database sakila.db" << endl;
	}

	//display the main menu and handle user choices
	cout << "Welcome to Sakila" << endl;
	choice = mainMenu();

	while (true)
	{
		switch (choice) 
		{
			case 1: 
				viewRental(mydb); 
				break;
			case 2: 
				viewCustomer(mydb); 
				break;
			case 3: 
				addRental(mydb); 
				break;
			case -1: 
				return 0;
			default: 
				cout << "That is not a valid choice." << endl;
		}
		cout << "\n\n";
		choice = mainMenu();
	}
	
} 

void printMainMenu()
{
	cout << "Please choose an option (enter -1 to quit):  " << endl;
	cout << "1. View the rentals for a customer" << endl;
	cout << "2. View Customer Information" << endl;
	cout << "3. Add a New Rental" << endl;
	cout << "Enter Choice: ";
}

int mainMenu()
{
	int choice = 0;

	printMainMenu();
	cin >> choice;
	while ((!cin || choice < 1 || choice > 3) && choice != -1)
	{
		if (!cin)
		{
			cin.clear();
			cin.ignore(INT_MAX, '\n');
		}
		cout << "That is not a valid choice." << endl
			 << endl;
		printMainMenu();
		cin >> choice;
	}
	return choice;
}

void viewRental(sqlite3 *db)
{
	string query = "SELECT customer_id, first_name, last_name FROM customer ";
	sqlite3_stmt *pRes;
	string m_strLastError;
	string query2;
	string cusID;
	string cus_fname, cus_lname;
	if (sqlite3_prepare_v2(db, query.c_str(), -1, &pRes, NULL) != SQLITE_OK)
	{
		m_strLastError = sqlite3_errmsg(db);
		sqlite3_finalize(pRes);
		cout << "There was an error: " << m_strLastError << endl;
		return;
	}
	else
	{
		int columnCount = sqlite3_column_count(pRes);
		int i = 0, choice = 0, rowsPerPage, totalRows;
		sqlite3_stmt *pRes2;
		cout << left;
		int res;
		do
		{
			res = sqlite3_step(pRes);
			i++;

		} while (res == SQLITE_ROW);
		totalRows = i - 1;
		sqlite3_reset(pRes);
		cout << "There are " << i - 1 << " rows in the result.  How many do you want to see per page?" << endl;
		cin >> rowsPerPage;
		while (!cin || rowsPerPage < 0)
		{
			if (!cin)
			{
				cin.clear();
				cin.ignore(INT_MAX, '\n');
			}
			cout << "That is not a valid choice! Try again!" << endl;
			cout << "There are " << i << " rows in the result.  How many do you want to see per page?" << endl;
		}
		if (rowsPerPage > i)
			rowsPerPage = i;
		i = 0;

		while (choice == 0 || choice == -1)
		{
			if (i == 0)
				cout << "Please choose the customer you want to see rentals for (enter 0 to go to the next page):" << endl;
			else if (i + rowsPerPage < totalRows)
				cout << "Please choose the customer you want to see rentals for (enter 0 to go to the next page or -1 to go to the previous page):" << endl;
			else
				cout << "Please choose the customer you want to see rentals for (enter -1 to go to the previous page):" << endl;
			printCustomerPage(pRes, rowsPerPage, i);
			cin >> choice;
		
			while (!(cin) || choice < -1 || choice > totalRows)
			{
				if (!cin)
				{
					cin.clear();
					cin.ignore(INT_MAX, '\n');
				}
				cout << "That is not a valid choice! Try again!" << endl;
				cin >> choice;
			}
			if (choice == 0)
			{
				i = i + rowsPerPage;

				if (i >= totalRows)
				{
					i = totalRows - rowsPerPage;
					sqlite3_reset(pRes);
					for (int j = 0; j < i; j++)
					{
						sqlite3_step(pRes);
					}
				}
			}
			else if (choice == -1)
			{
				i = i - rowsPerPage;
				if (i < 0)
					i = 0;
				sqlite3_reset(pRes);
				for (int j = 0; j < i; j++)
					sqlite3_step(pRes);
			}
		}
		sqlite3_reset(pRes);
		for (int i = 0; i < choice; i++)
			sqlite3_step(pRes);
		cusID = reinterpret_cast<const char *>(sqlite3_column_text(pRes, 0));
		cus_fname = reinterpret_cast<const char *>(sqlite3_column_text(pRes, 1));
		cus_lname = reinterpret_cast<const char *>(sqlite3_column_text(pRes, 2));
		sqlite3_finalize(pRes);
		query2 = "select rental_id, rental_date, return_date, staff.first_name || ' ' || staff.last_name as 'Staff Name', ";
		query2 += "film.title, film.description, film.rental_rate ";
		query2 += "from rental join staff on rental.staff_id = staff.staff_id ";
		query2 += "join inventory on rental.inventory_id = inventory.inventory_id ";
		query2 += "join film on film.film_id = inventory.film_id ";
		query2 += "where customer_id = " + cusID;

		if (sqlite3_prepare_v2(db, query2.c_str(), -1, &pRes2, NULL) != SQLITE_OK)
		{
			m_strLastError = sqlite3_errmsg(db);
			sqlite3_finalize(pRes2);
			cout << "There was an error: " << m_strLastError << endl;
			return;
		}
		else
		{
			columnCount = sqlite3_column_count(pRes);
			i = 0;
			choice = 0;

			do
			{
				res = sqlite3_step(pRes2);
				i++;

			} while (res == SQLITE_ROW);
			totalRows = i;
			sqlite3_reset(pRes2);
			cout << "There are " << i << " rows in the result.  How many do you want to see per page?" << endl;
			cin >> rowsPerPage;
			while (!cin || rowsPerPage < 0)
			{
				if (!cin)
				{
					cin.clear();
					cin.ignore(INT_MAX, '\n');
				}
				cout << "That is not a valid choice! Try again!" << endl;
				cout << "There are " << i << " rows in the result.  How many do you want to see per page?" << endl;
			}
			if (rowsPerPage > i)
				rowsPerPage = i;
			i = 0;

			while (choice == 0 || choice == -1)
			{
				if (i == 0)
					cout << "Please choose the rental you want to see (enter 0 to go to the next page):" << endl;
				else if (i + rowsPerPage < totalRows)
					cout << "Please choose the rental you want to see (enter 0 to go to the next page or -1 to go to the previous page):" << endl;
				else
					cout << "Please choose the rental you want to see (enter -1 to go to the previous page):" << endl;
				printRentalPage(pRes2, rowsPerPage, i);
				cin >> choice;
			
				while (!(cin) || choice < -1 || choice > totalRows)
				{
					if (!cin)
					{
						cin.clear();
						cin.ignore(INT_MAX, '\n');
					}
					cout << "That is not a valid choice! Try again!" << endl;
					cin >> choice;
				}
				if (choice == 0)
				{
					i = i + rowsPerPage;
					if (i >= totalRows)
					{
						i = totalRows - rowsPerPage;
						sqlite3_reset(pRes2);
						for (int j = 0; j < i; j++)
							sqlite3_step(pRes2);
					}
				}
				else if (choice == -1)
				{
					i = i - rowsPerPage;
					if (i < 0)
						i = 0;
					sqlite3_reset(pRes2); 
					for (int j = 0; j < i; j++)
						sqlite3_step(pRes2);
				}
			}
			sqlite3_reset(pRes2);
			for (int i = 0; i < choice; i++)
				sqlite3_step(pRes2);
		}
		string rentalID = reinterpret_cast<const char *>(sqlite3_column_text(pRes2, 0));
		string rentalDate = reinterpret_cast<const char *>(sqlite3_column_text(pRes2, 1));
		string returnDate;
		if(sqlite3_column_type(pRes2,2) != SQLITE_NULL)
			returnDate = reinterpret_cast<const char *>(sqlite3_column_text(pRes2, 2));
		else 
			returnDate = "";
		string staff = reinterpret_cast<const char *>(sqlite3_column_text(pRes2, 3));
		string filmTitle = reinterpret_cast<const char *>(sqlite3_column_text(pRes2, 4));
		string filmdescription = reinterpret_cast<const char *>(sqlite3_column_text(pRes2, 5));
		string rentalRate = reinterpret_cast<const char *>(sqlite3_column_text(pRes2, 6));
		cout << showpoint << fixed << setprecision(2);
		cout << "Rental Date: " << rentalDate << endl;
		cout << "Staff: " << staff << endl;
		cout << "Customer: " << cus_fname << " " << cus_lname << endl;
		cout << "Film Information:" << endl;
		cout << filmTitle << " - " << filmdescription << " $" << rentalRate << endl;
		cout << "Return Date: " << returnDate << endl;
		sqlite3_finalize(pRes2);
	}
}

void printCustomerPage(sqlite3_stmt *res, int rowsPerPage, int startNum)
{
	int stop, i = 1;
	do
	{
		stop = sqlite3_step(res);
		if (stop != SQLITE_ROW)
			break;
		cout << i + startNum << ". ";
		if (sqlite3_column_type(res, 0) != SQLITE_NULL)
			cout << sqlite3_column_text(res, 0) << " - ";
		if (sqlite3_column_type(res, 1) != SQLITE_NULL)
			cout << sqlite3_column_text(res, 1) << " ";
		if (sqlite3_column_type(res, 2) != SQLITE_NULL)
			cout << sqlite3_column_text(res, 2) << " ";
		cout << endl;
		i++;

	} while (i <= rowsPerPage);
}

void printRentalPage(sqlite3_stmt *res, int rowsPerPage, int startNum)
{
	int stop, i = 1;
	do
	{
		stop = sqlite3_step(res);
		if (stop != SQLITE_ROW)
			break;
		cout << i + startNum << ". ";
		if (sqlite3_column_type(res, 0) != SQLITE_NULL)
			cout << sqlite3_column_text(res, 0) << " - ";
		if (sqlite3_column_type(res, 1) != SQLITE_NULL)
			cout << sqlite3_column_text(res, 1) << " ";
		cout << endl;
		i++;

	} while (i <= rowsPerPage);
}

void viewCustomer(sqlite3 *db)
{
	string query = "SELECT customer_id, last_name, first_name "
	"FROM customer ORDER by customer_id";
	
	sqlite3_stmt *pRes = nullptr; //handle for the prepared statement

	//prepare the SQL statement
	//db is the database connection, query.c_str() is the SQL statement, -1 means the SQL statement is null-terminated, &pRes is the pointer to the prepared statement, and NULL means we don't need to know about any unused portion of the SQL statement
	if (sqlite3_prepare_v2(db, query.c_str(), -1, &pRes, NULL) != SQLITE_OK)
	{
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(pRes);
		return;
	}
	
	vector<int> customerIDs;
	vector<string> lastNames;
	vector<string> firstNames;	

	//retrieving and storing customer information
	//sqlite3_step(pRes) executes the prepared statement and advances to the next row of the result set. SQLITE_ROW indicates that there is a row of data available.
	while (sqlite3_step(pRes) == SQLITE_ROW) 
	{
		customerIDs.push_back(sqlite3_column_int(pRes, 0)); //first column is the customer_id, which is an integer
		lastNames.push_back(reinterpret_cast<const char*>(sqlite3_column_text(pRes, 1))); //second column is the last_name, which is a string
		firstNames.push_back(reinterpret_cast<const char*>(sqlite3_column_text(pRes, 2))); //third column is the first_name, which is a string
	}

	sqlite3_finalize(pRes); //finalize the prepared statement to release resources

	int totalRows = customerIDs.size();
	int rowsPerPage = 0;
	int choice = 0;
	int startNum = 0;

	//menu for displaying customer information 
	cout << "Please choose the customer you want to see: " << endl;
	cout << "There are " << totalRows << " rows in the result. How many do you want to see per page?" << endl;

	cin >> rowsPerPage;

	//validate user input for rows per page
	while (!cin || rowsPerPage < 0)
	{
		if (!cin)
		{
			//clear the error state of cin and ignore the rest of the line to prevent infinite loop
			cin.clear();
			cin.ignore(INT_MAX, '\n');
		}
		cout << "That is not a valid choice! Try again!" << endl;
		cout << "There are " << totalRows << " rows in the result. How many do you want to see per page?" << endl;
		cin >> rowsPerPage; 
	}

	//adjust rowsPerPage if it exceeds totalRows
	if (rowsPerPage > totalRows)
		rowsPerPage = totalRows;

	//displaying customer information in pages
	while (choice == 0 || choice == -1)
	{
		if (startNum == 0) //first page, user goes forward only
			cout << "Please choose the customer you want to see (enter 0 to go to the next page):" << endl;
		else if (startNum + rowsPerPage < totalRows) //middle pages, user can go forward or backward
			cout << "Please choose the customer you want to see (enter 0 to go to the next page or -1 to go to the previous page):" << endl;
		else //last page, user can go backward only
			cout << "Please choose the customer you want to see (enter -1 to go to the previous page):" << endl;

		int endNum = startNum + rowsPerPage;

		if (endNum > totalRows)
			endNum = totalRows;

		for (int i = startNum; i < endNum; i++) {
			cout << i + 1 << ". "
			<< customerIDs[i] << " - "
			<< lastNames[i] << " "
			<< firstNames[i] << endl;
		}

		cin >> choice;

		while (!cin || choice < -1 || choice > totalRows)
		{
			if (!cin)
			{
				cin.clear();
				cin.ignore(INT_MAX, '\n');
			}
			cout << "That is not a valid choice! Try again!" << endl;
			cin >> choice;
		}

		if (choice == 0) //user wants to go to the next page
		{
			if (startNum + rowsPerPage < totalRows)
				startNum += rowsPerPage;
			else
				choice = 0;
		}
		else if (choice == -1) //user wants to go to the previous page
		{
			if (startNum > 0)
				startNum -= rowsPerPage;
			else
				choice = 0;
		}
	
	}

	int selectedIndex = customerIDs[choice - 1]; //adjust for 0-based index

	string query2 = "SELECT customer.first_name, customer.last_name, "
	"address.address, address.district, city.city, "
	"address.postal_code, address.phone, customer.email, "
	"customer.active, customer.last_update "
	"FROM customer "
	"JOIN address ON customer.address_id = address.address_id "
	"JOIN city ON address.city_id = city.city_id "
	"WHERE customer.customer_id = ?";
	

	sqlite3_stmt *pRes2 = nullptr; //handle for the prepared statement

	if (sqlite3_prepare_v2(db, query2.c_str(), -1, &pRes2, NULL) != SQLITE_OK)
	{
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(pRes2);
		return;
	}

	sqlite3_bind_int(pRes2, 1, selectedIndex); //bind the selected customer_id to the prepared statement

	if (sqlite3_step(pRes2) == SQLITE_ROW) //execute the prepared statement and check if there are rows returned
	{
		cout << "----Customer Information----" << endl;
		cout << "Name: " << sqlite3_column_text(pRes2, 0) << " " << sqlite3_column_text(pRes2, 1) << endl;
		cout << "Address: " << sqlite3_column_text(pRes2, 2) << ", " << sqlite3_column_text(pRes2, 3) << ", " << sqlite3_column_text(pRes2, 4) << endl;
		cout << "Postal Code: " << sqlite3_column_text(pRes2, 5) << endl;
		cout << "Phone: " << sqlite3_column_text(pRes2, 6) << endl;
		cout << "Email: " << sqlite3_column_text(pRes2, 7) << endl;
		cout << "Active: " << (sqlite3_column_int(pRes2, 8) ? "Yes" : "No") << endl;
		cout << "Last Update: " << sqlite3_column_text(pRes2, 9) << endl;
	}
	else
	{
		cout << "No customer information found." << endl;
	}

	sqlite3_finalize(pRes2); //finalize the prepared statement to release resources

	
 }

void addRental(sqlite3 *db) {

	//
	vector<int> customerIDs;
	vector<string> firstNames;
	vector<string> lastNames;

	string query = "SELECT customer_id, first_name, last_name FROM customer ORDER BY customer_id";
	sqlite3_stmt *pRes = nullptr; //handle for the prepared statement

	//prepare the SQL statement
	if (sqlite3_prepare_v2(db, query.c_str(), -1, &pRes, NULL) != SQLITE_OK) { //check if the database connection was successful
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(pRes); 
		return;
	}

	//retriving customer records 
	while (sqlite3_step(pRes) == SQLITE_ROW) {
		customerIDs.push_back(sqlite3_column_int(pRes, 0)); //first column is the customer_id, which is an integer
		firstNames.push_back(reinterpret_cast<const char*>(sqlite3_column_text(pRes, 1))); //second column is the first_name, which is a string
		lastNames.push_back(reinterpret_cast<const char*>(sqlite3_column_text(pRes, 2))); //third column is the last_name, which is a string
	}

	//releases prepared statement
	sqlite3_finalize(pRes);
	
	//check to see if there are customers
	if (customerIDs.empty()) {
    	cout << "There are no customers available." << endl;
    	return;
	}

	//customer menu
	cout << "Please choose an option (enter -1 to quit): " << endl;
	//displaying customer information stored in the vector
	for (int i =0; i < customerIDs.size(); i++){
		cout << i +1 << ". " << customerIDs[i] << " - " << firstNames[i] << " " << lastNames[i] << endl;
	}

	//user selection
	int choice = 0;
	cout << "Enter Choice: ";
	cin >> choice;

	//validate user input for customer choice
	while (!cin || choice < 1 || choice > customerIDs.size()) {
		//clear the error state of cin and ignore the rest of the line to prevent infinite loop
		if (!cin) {
			cin.clear();
			cin.ignore(INT_MAX, '\n');
		}
		cout << "That is not a valid choice! Try again!" << endl;
		cout << "Enter Choice: ";
		cin >> choice;
	}

	int selectedCustomerID = customerIDs[choice - 1]; //adjust for 0-based index


	//movie 
	vector<int> inventoryIDs;
	vector<string> filmTitles;

	//movie query
	string filmQuery = "SELECT inventory.inventory_id, film.title "
		"FROM inventory "
		"JOIN film ON inventory.film_id = film.film_id "
		"WHERE inventory.inventory_id NOT IN "
		"(SELECT inventory_id FROM rental WHERE return_date IS NULL) "//excludes rentals with an active rental
		"ORDER BY film.title";
	
	sqlite3_stmt *filmResult = nullptr; //handle for the prepared statement

	if (sqlite3_prepare_v2(db, filmQuery.c_str(), -1, &filmResult, NULL) != SQLITE_OK) { //check if the database connection was successful
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(filmResult); 
		return;
	}

	while (sqlite3_step(filmResult) == SQLITE_ROW) {
		inventoryIDs.push_back(sqlite3_column_int(filmResult, 0)); //first column is the inventory_id, which is an integer
		filmTitles.push_back(reinterpret_cast<const char*>(sqlite3_column_text(filmResult, 1))); //second column is the film title, which is a string
	}

	sqlite3_finalize(filmResult); //finalize the prepared statement to release resources


	if (inventoryIDs.empty()) {
    cout << "There are no available movies for rental." << endl;
    return;
	}

	//movie menu
	cout << "Please choose the film you want to rent (enter 0 to go to the next page): " << endl;
	//displaying film information
	for (int i = 0; i < inventoryIDs.size(); i++) {
		cout << i + 1 << ". " << inventoryIDs[i] << " - " << filmTitles[i] << endl;
	}

	int filmChoice = 0;
	cout << "Enter Choice: ";
	cin >> filmChoice;

	//validate user input for film choice
	while (!cin || filmChoice < 1 || filmChoice > inventoryIDs.size()) {
		//clear the error state of cin and ignore the rest of the line to prevent infinite loop
		if (!cin) {
			cin.clear();
			cin.ignore(INT_MAX, '\n');
		}
		cout << "That is not a valid choice! Try again!" << endl;
		cout << "Enter Choice: ";
		cin >> filmChoice;
	}

	int selectedInventoryID = inventoryIDs[filmChoice - 1]; //adjust for 0-based index

	
	//staff 
	vector<int> staffIDs;
	vector<string> staffFirstNames;
	vector<string> staffLastNames;

	string staffQuery = "SELECT staff_id, first_name, last_name FROM staff ORDER BY staff_id";

	sqlite3_stmt *staffResult = nullptr; //handle for the prepared statement

	if (sqlite3_prepare_v2(db, staffQuery.c_str(), -1, &staffResult, NULL) != SQLITE_OK) { //check if the database connection was successful
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(staffResult); 
		return;
	}

	while (sqlite3_step(staffResult) == SQLITE_ROW) {
		staffIDs.push_back(sqlite3_column_int(staffResult, 0)); //first column is the staff_id, which is an integer
		staffFirstNames.push_back(reinterpret_cast<const char*>(sqlite3_column_text(staffResult, 1))); //second column is the first_name, which is a string
		staffLastNames.push_back(reinterpret_cast<const char*>(sqlite3_column_text(staffResult, 2))); //third column is the last_name, which is a string
	}
	sqlite3_finalize(staffResult); //finalize the prepared statement to release resources

	if (staffIDs.empty()) {
    	cout << "There are no staff members available." << endl;
    	return;
	}

	cout << "Please choose the staff member logging the transaction:" << endl;
	
	for (int i = 0; i < staffIDs.size(); i++) {
		cout << i + 1 << ". " << staffIDs[i] << " - " << staffFirstNames[i] << " " << staffLastNames[i] << endl;
	}

	int staffChoice = 0;
	cout << "Enter Choice: ";
	cin >> staffChoice;

	//validate user input for staff choice
	while (!cin || staffChoice < 1 || staffChoice > staffIDs.size()) {
		//clear the error state of cin and ignore the rest of the line to prevent infinite loop
		if (!cin) {
			cin.clear();
			cin.ignore(INT_MAX, '\n');
		}
		cout << "That is not a valid choice! Try again!" << endl;
		cout << "Enter Choice: ";
		cin >> staffChoice;
	}

	int selectedStaffID = staffIDs[staffChoice - 1]; //default to the first staff member if none is selected


	//retriving rental price 
	string amountQuery = "SELECT film.rental_rate FROM inventory "
		"JOIN film ON inventory.film_id = film.film_id "
		"WHERE inventory.inventory_id = ?"; //placeholder

	sqlite3_stmt *amountResult = nullptr; //handle for the prepared statement

	if (sqlite3_prepare_v2(db, amountQuery.c_str(), -1, &amountResult, NULL) != SQLITE_OK) { //check if the database connection was successful
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(amountResult); 
		return;
	}


	//retriving actual inventory ID
	if (sqlite3_bind_int(amountResult, 1, selectedInventoryID) != SQLITE_OK) {
		cout << "There was an error binding the inventory ID: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(amountResult);
		return;
	}

	//retriving rental rate 
	double rentalRate = 0.0;

	if (sqlite3_step(amountResult) == SQLITE_ROW) {
		rentalRate = sqlite3_column_double(amountResult, 0); //first column is the rental_rate, which is a double
		cout << "The rental rate for the selected movie is: $" << fixed << setprecision(2) << rentalRate << endl;
	}

	sqlite3_finalize(amountResult); //finalize the prepared statement to release resources

	//beginning transaction 

	char *errMsg = nullptr;

	if (sqlite3_exec(db, "BEGIN TRANSACTION;", NULL, NULL, &errMsg) != SQLITE_OK) {
    	cout << "Transaction error: " << errMsg << endl;
    	sqlite3_free(errMsg);
    	return;
	}

	//inserting new row in rental table
	string rentalQuery = "INSERT INTO rental "
    "(rental_date, inventory_id, customer_id, return_date, staff_id) "
    "VALUES (datetime('now'), ?, ?, NULL, ?)";

	sqlite3_stmt *rentalResult = nullptr;

	if (sqlite3_prepare_v2(db, rentalQuery.c_str(), -1, &rentalResult, NULL) != SQLITE_OK) { //check if the database connection was successful
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(rentalResult); 
		sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
		return;
	}

	if (sqlite3_bind_int(rentalResult, 1, selectedInventoryID) != SQLITE_OK ||
		sqlite3_bind_int(rentalResult, 2, selectedCustomerID) != SQLITE_OK ||
		sqlite3_bind_int(rentalResult, 3, selectedStaffID) != SQLITE_OK) {
		cout << "There was an error binding the parameters: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(rentalResult);
		sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
		return;
	}


	if (sqlite3_step(rentalResult) != SQLITE_DONE) {
		cout << "There was an error inserting the rental: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(rentalResult);
		sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
		return;
	}


	sqlite3_finalize(rentalResult); //finalize the prepared statement to release resources

	//after a successful transaction, retrieve rental record we just inserted
	sqlite3_int64 rentalID = sqlite3_last_insert_rowid(db); //get the last inserted row ID for the rental

	//payment
	
	string paymentQuery = "INSERT INTO payment "
    "(customer_id, staff_id, rental_id, amount, payment_date) "
    "VALUES (?, ?, ?, ?, datetime('now'))";

	sqlite3_stmt *paymentResult = nullptr;

	if (sqlite3_prepare_v2(db, paymentQuery.c_str(), -1, &paymentResult, NULL) != SQLITE_OK) { //check if the database connection was successful
		cout << "There was an error: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(paymentResult); 
		sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
		return;
	}

	if (sqlite3_bind_int(paymentResult, 1, selectedCustomerID) != SQLITE_OK ||
		sqlite3_bind_int(paymentResult, 2, selectedStaffID) != SQLITE_OK ||
		sqlite3_bind_int64(paymentResult, 3, rentalID) != SQLITE_OK ||
		sqlite3_bind_double(paymentResult, 4, rentalRate) != SQLITE_OK) {
		cout << "There was an error binding the parameters: " << sqlite3_errmsg(db) << endl;
		sqlite3_finalize(paymentResult);
		sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
		return;
	}

	if (sqlite3_step(paymentResult) != SQLITE_DONE) {
    	cout << "There was an error inserting the payment: " << sqlite3_errmsg(db) << endl;
    	sqlite3_finalize(paymentResult);
		sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
    	return;
	}

	sqlite3_finalize(paymentResult);

	sqlite3_int64 paymentID = sqlite3_last_insert_rowid(db);


	if (sqlite3_exec(db, "COMMIT;", NULL, NULL, &errMsg) != SQLITE_OK) {
		cout << "There was an error committing the transaction: " << errMsg << endl;
		sqlite3_free(errMsg);
		errMsg = nullptr;
		sqlite3_exec(db, "ROLLBACK;", NULL, NULL, NULL);
		return;
	}

	cout << "Rental successfully added!" << endl;
	cout << "Rental ID: " << rentalID << endl;
	cout << "Payment ID: " << paymentID << endl;


}
	



	