#include "library.h"
#include<fstream>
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
vector<Book> Library::searchByTitle(const string& t)
{
	vector<Book> result;
	for (Book b : books.getAll())
	{
		if (b.title.find(t) != string::npos)            //npos means not found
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
		list.push_back({ isbn, title, author, stoi(qty), stoi(avail) });
	}
	insertBalanced(books, list, 0, (int)list.size() - 1);   // put them in the tree

	// 2. members: 2 lines per member
	while (getline(memberFile, name) && getline(memberFile, id)) {
		members.insert({ name, stoi(id) });
	}

	// 3. loans: 3 lines per loan
	while (getline(loanFile, isbn) && getline(loanFile, id) && getline(loanFile, due)) {
		loans.push_back({ isbn, stoi(id), static_cast<time_t>(stoll(due)) });
	}

	// 4. reservations: 2 lines each (books must be loaded first)
	while (getline(resFile, isbn) && getline(resFile, id)) {
		Node* n = books.find(isbn);
		if (n) n->res.enqueue(stoi(id));     // join that book's queue
	}
}
