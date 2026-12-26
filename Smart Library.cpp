#include "library.h"
#include<fstream>
#include <iostream>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <cstdlib>
using namespace std;

bool Library::addbook(const Book& b)
{
	if (b.quantity < 1)
		return false;
	Book bk = b;   //copy of refrenced book to be added
	bk.available = bk.quantity;
	return books.insert(bk);
}
bool Library::removebook(const string& isbn)
{
	Node* n = books.find(isbn);
	if (!n || n->book.available < n->book.quantity || !n->res.empty())    //if book is not available or it is borrowed or it is reserved
		return false;
	return books.remove(isbn);
}
Book* Library:: findbook(const string& isbn)
{
	Node* n = books.find(isbn);
	return n ? &n->book : nullptr;
}
static string toLower(string s) {
	transform(s.begin(), s.end(), s.begin(),
		[](unsigned char ch) { return static_cast<char>(tolower(ch)); });
	return s;
}
vector<Book> Library::searchByTitle(const string& t)
{
	vector<Book> result;
	const string key = toLower(t);
	for (const Book& b : books.getAll())
	{
		if (toLower(b.title).find(key) != string::npos)            //npos means not found
			result.push_back(b);
	}
	return result;
}
vector<Book> Library::getAvailableBooks()
{
	vector<Book> avail;
	for (const Book& b : books.getAll())
	{
		if (b.available > 0)
			avail.push_back(b);
	}
	return avail;
}
vector<Book> Library::GetAllBooks()
{
	return books.getAll();
}

//member functions
bool Library::addmember(const Member& m)
{
	return members.insert(m);
}
bool Library::removemember(int id)
{
	for (const Loan& l : loans)
	{
		if (l.memberid == id)
			return false;
	}
	for (const Book& b : books.getAll())
	{
		Node* n = books.find(b.isbn);
		if (n && n->res.contains(id)) 
			return false;
	}
	return members.remove(id);
}
Member* Library::findmember(int id)
{
	return members.find(id);
}
vector<Member> Library::GetAllMembers()
{
	return members.getAll();
}
Status Library::borrowBook(const string& isbn, int memberId)
{
	Node* n = books.find(isbn);
	if (!n) return Status::BookNotFound;
	if (!members.find(memberId)) return Status::MemberNotFound;
	for (Loan l : loans)
	{
		if (l.isbn == isbn && l.memberid == memberId)
			return Status::AlreadyBorrowed;
	}
	if (n->book.available == 0) return Status::NotAvailable;
	if (!n->res.empty())
	{
		if (n->res.front() != memberId)
			return Status::NotAvailable;
		n->res.dequeue();    //if they are at the front of queue
	}
	n->book.available--;
	loans.push_back({ isbn, memberId, time(nullptr) + 21 * 24 * 60 * 60 });
	return Status::Success;
}
Status Library::returnBook(const string& isbn, int memberId) {
	Node* n = books.find(isbn);
	if (!n) return Status::BookNotFound;
	for (size_t i = 0; i < loans.size(); i++)
		if (loans[i].isbn == isbn && loans[i].memberid == memberId) {
			loans.erase(loans.begin() + i);
			n->book.available++;
			return Status::Success;
		}
	return Status::NotBorrowed;
}
Status Library::reserveBook(const string& isbn, int memberId) {
	Node* n = books.find(isbn);
	if (!n) return Status::BookNotFound;
	if (!members.find(memberId)) return Status::MemberNotFound;
	for (const Loan& l : loans)
		if (l.isbn == isbn && l.memberid == memberId) return Status::AlreadyBorrowed;
	if (n->res.contains(memberId)) return Status::AlreadyReserved;
	if (n->book.available > 0 && n->res.empty()) return Status::Available;
	n->res.enqueue(memberId);
	return Status::Success;
}
vector<Loan> Library::overdueLoans(time_t today)  {
	vector<Loan> result;
	for (const Loan& l : loans)
		if (today > l.duedate) result.push_back(l);
	return result;
}
static void insertBalanced(BST& tree, const vector<Book>& list, int low, int high) {
	if (low > high) return;
	int mid = (low + high) / 2;
	tree.insert(list[mid]);
	insertBalanced(tree, list, low, mid - 1);
	insertBalanced(tree, list, mid + 1, high);
}
void Library::save() const {
	ofstream bookFile("books.txt"), memberFile("members.txt"),
		loanFile("loans.txt"), resFile("reservations.txt");

	for (const Book& b : books.getAll()) {
		bookFile << b.isbn << '\n' << b.title << '\n' << b.author << '\n'
			<< b.quantity << '\n' << b.available << '\n';
		for (int id : books.find(b.isbn)->res.getAll())
			resFile << b.isbn << '\n' << id << '\n';
	}
	for (const Member& m : members.getAll())
		memberFile << m.name << '\n' << m.id << '\n';
	for (const Loan& l : loans)
		loanFile << l.isbn << '\n' << l.memberid << '\n' << l.duedate << '\n';
}

void Library::load() {
	if (loaded) return;
	loaded = true;
	// open the four files for reading
	ifstream bookFile("books.txt"), memberFile("members.txt"),
		loanFile("loans.txt"), resFile("reservations.txt");

	// every line is read as text
	string isbn, title, author, qty, avail, name, id, due;

	// 1. books: 5 lines per book
	vector<Book> list;
	while (getline(bookFile, isbn) && getline(bookFile, title) &&
		getline(bookFile, author) && getline(bookFile, qty) &&
		getline(bookFile, avail)) {
		try {
			list.push_back({ isbn, title, author, stoi(qty), stoi(avail) });
		}
		catch (const exception&) {
			cerr << "Warning: skipped bad book record " << isbn << '\n';
		}
	}
	insertBalanced(books, list, 0, (int)list.size() - 1);   // put them in the tree

	// 2. members: 2 lines per member
	while (getline(memberFile, name) && getline(memberFile, id)) {
		try {
			members.insert({ name, stoi(id) });
		}
		catch (const exception&) {
			cerr << "Warning: skipped bad member record " << name << '\n';
		}
	}

	// 3. loans: 3 lines per loan
	while (getline(loanFile, isbn) && getline(loanFile, id) && getline(loanFile, due)) {
		try {
			loans.push_back({ isbn, stoi(id), static_cast<time_t>(stoll(due)) });
		}
		catch (const exception&) {
			cerr << "Warning: skipped bad loan record " << isbn << '\n';
		}
	}

	// 4. reservations: 2 lines each (books must be loaded first)
	while (getline(resFile, isbn) && getline(resFile, id)) {
		Node* n = books.find(isbn);
		try {
			if (n) n->res.enqueue(stoi(id));     // join that book's queue
		}
		catch (const exception&) {
			cerr << "Warning: skipped bad reservation record " << isbn << '\n';
		}
	}
}

// ---------- menu ----------
static Library lib;

static string ask(const string& prompt) {
	cout << prompt;
	string s;
	if (!getline(cin, s)) { lib.save(); exit(0); }
	return s;
}

static int askNumber(const string& prompt) {
	while (true) {
		string s = ask(prompt);
		try {
			size_t used = 0;
			int n = stoi(s, &used);
			if (used == s.size()) return n;
		}
		catch (const exception&) {}
		cout << "Please enter a number.\n";
	}
}

static const char* message(Status s) {
	switch (s) {
	case Status::Success: return "Done.";
	case Status::BookNotFound: return "Book not found.";
	case Status::MemberNotFound: return "Member not found.";
	case Status::NotAvailable: return "No copy available for you right now.";
	case Status::NotBorrowed: return "This member has not borrowed this book.";
	case Status::AlreadyReserved: return "Already reserved.";
	case Status::AlreadyBorrowed: return "Already borrowed.";
	case Status::Available: return "A copy is available, borrow it directly.";
	}
	return "Unknown result.";
}

static void show(const vector<Book>& books) {
	if (books.empty()) cout << "No books.\n";
	for (const Book& b : books)
		cout << b.isbn << " | " << b.title << " | " << b.author
			<< " | " << b.available << "/" << b.quantity << " available\n";
}

int main() {
	lib.load();
	while (true) {
		cout << "\n=== Smart Library ===\n"
			" 1. Add book          2. Remove book\n"
			" 3. Search by title   4. All books\n"
			" 5. Available books   6. Add member\n"
			" 7. Remove member     8. All members\n"
			" 9. Borrow           10. Return\n"
			"11. Reserve          12. Overdue loans\n"
			" 0. Save and exit\n";
		int choice = askNumber("Choice: ");
		if (choice == 0) break;
		switch (choice) {
		case 1: {
			Book b;
			b.isbn = ask("ISBN: ");
			b.title = ask("Title: ");
			b.author = ask("Author: ");
			b.quantity = askNumber("Copies: ");
			cout << (!b.isbn.empty() && lib.addbook(b) ? "Book added.\n"
				: "Not added (empty or duplicate ISBN, or copies below 1).\n");
			break;
		}
		case 2:
			cout << (lib.removebook(ask("ISBN: ")) ? "Removed.\n"
				: "Not removed (not found, borrowed or reserved).\n");
			break;
		case 3: show(lib.searchByTitle(ask("Title: "))); break;
		case 4: show(lib.GetAllBooks()); break;
		case 5: show(lib.getAvailableBooks()); break;
		case 6: {
			Member m;
			m.name = ask("Name: ");
			m.id = askNumber("Member ID: ");
			cout << (lib.addmember(m) ? "Member added.\n"
				: "Not added (ID must be positive and unused).\n");
			break;
		}
		case 7:
			cout << (lib.removemember(askNumber("Member ID: ")) ? "Removed.\n"
				: "Not removed (not found, or has a loan or reservation).\n");
			break;
		case 8:
			for (const Member& m : lib.GetAllMembers())
				cout << m.id << " | " << m.name << '\n';
			break;
		case 9: case 10: case 11: {
			string isbn = ask("ISBN: ");
			int id = askNumber("Member ID: ");
			Status s = choice == 9 ? lib.borrowBook(isbn, id)
				: choice == 10 ? lib.returnBook(isbn, id)
				: lib.reserveBook(isbn, id);
			cout << message(s) << '\n';
			break;
		}
		case 12: {
			vector<Loan> late = lib.overdueLoans(time(nullptr));
			if (late.empty()) cout << "No overdue loans.\n";
			for (const Loan& l : late)
				cout << "ISBN " << l.isbn << " | member " << l.memberid << '\n';
			break;
		}
		default: cout << "Invalid choice.\n";
		}
		lib.save();
	}
	lib.save();
}
