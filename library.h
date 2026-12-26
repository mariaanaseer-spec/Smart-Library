#pragma once
#include "datastruct.h"
#include <ctime>
using namespace std;

struct Loan
{
	string isbn;
	int memberid;
	time_t duedate;
};
enum class Status{Success, BookNotFound, MemberNotFound,NotAvailable,NotBorrowed,AlreadyReserved, AlreadyBorrowed, Available};
class Library
{
private:
	BST books;
	Hashtable members;
	vector <Loan> loans;
	bool loaded = false;    // stops load() from adding everything twice
public:
	//functions for books
	bool addbook(const Book& b);
	bool removebook(const string& isbn);
	Book* findbook(const string& isbn);
	vector<Book> searchByTitle(const string& t);
	vector<Book> getAvailableBooks();
	vector<Book> GetAllBooks();

	//Members functions
	bool addmember(const Member& m);
	bool removemember( int id);
	Member* findmember( int id);
	vector<Member>GetAllMembers();

	//activites that members will perform on books
	Status borrowBook(const string& isbn, int memberId);
	Status returnBook(const string& isbn, int memberId);
	Status reserveBook(const string& isbn, int memberId);
	vector<Loan> overdueLoans(time_t today);

	// files
	void save() const;
	void load();
};
