#pragma once
#include <string>
#include<vector>
#include <utility>

using namespace std;
struct Book
{
	string isbn;
	string title;
	string author;
	int quantity = 1;     // total copies owned
	int available = 1;    // copies that are available
};
struct Member
{
	string name;
	int id;
};
class Queue
{
	struct Qnode { int memid; Qnode* next = nullptr; };  //reservations for book borrowing
	Qnode* head=nullptr, * tail = nullptr;      // head is front, tail is rear
	public:
		Queue() = default;
		~Queue() { while (!empty()) dequeue(); }
		Queue(const Queue&) = delete;              // copying would free the same nodes twice
		Queue& operator=(const Queue&) = delete;
		void swap(Queue& other)
		{
			std::swap(head, other.head);
			std::swap(tail, other.tail);
		}
		bool empty() { return head == nullptr; }
		bool contains(int id) const {
			for (Qnode* n = head; n; n = n->next)
				if (n->memid == id) return true;
			return false;
		}
		int front() { return head->memid; }
		void enqueue(int id)
		{
			Qnode* n = new Qnode{id};
			if (empty()) head = tail = n;
			else { tail->next = n; tail = n; }
		
		}
		void dequeue()
		{
			if (empty()) return;
			Qnode* old = head;
			head= head->next;
			if (!head) tail = nullptr; //if after removing, front points to null, then rear is also null
			delete old;
		}
		vector<int> getAll() const 
		{
			vector<int> ids;
			for (Qnode* n = head; n; n = n->next) ids.push_back(n->memid);
			return ids;
		}
	
};

struct Node
{
	Book book;
	Queue res;                           // (each book needs its own queue)
	Node* left = nullptr, * right = nullptr;
};
class BST
{
	Node* root = nullptr;
	static void inorder(Node* n, vector<Book>& list)   // inorder traversal k liye
	{
		if (!n)         //base case for recursion (if current spot is empty)
			return;
		inorder(n->left, list);
		list.push_back(n->book);
		inorder(n->right, list);
	}
	static void destroy(Node* n)    // delete children first, then the node
	{
		if (!n) return;
		destroy(n->left);
		destroy(n->right);
		delete n;
	}
public:
	BST() = default;
	~BST() { destroy(root); }
	BST(const BST&) = delete;
	BST& operator=(const BST&) = delete;
	bool insert(Book b)
	{
		if (root == nullptr) {
			root = new Node{ b };
			return true;
		}
		Node* cur = root;        // pointer for traversing to correct location
		Node* parent = nullptr;    //will always be 1 step behind cur
		while (cur != nullptr) {
			parent = cur;       // Remember the node we are about to leave

			if (b.isbn == cur->book.isbn) {
				return false;  
			}
			else if (b.isbn < cur->book.isbn) {
				cur = cur->left;       //move to left child
			}
			else {
				cur = cur->right;      //move to right child
			}
		}
		if (b.isbn < parent->book.isbn) {
			parent->left = new Node{b};
		}
		else {
			parent->right = new Node{b};
		}

		return true;
	}
	bool remove(const string& isbn)
	{
		Node* curr = root;
		Node* parent = nullptr;

		// Search for the node to delete while tracking its parent
		while (curr != nullptr && curr->book.isbn != isbn) {
			parent = curr;
			if (isbn < curr->book.isbn) {
				curr = curr->left;
			}
			else {
				curr = curr->right;
			}
		}

		// If curr is null, the book wasn't found in the tree
		if (curr == nullptr) {
			return false;
		}
		if (curr->left == nullptr || curr->right == nullptr)    //if node has 1 or no child
		{
			// Pick whichever child exists (or nullptr if neither exists)
			Node* child = (curr->left != nullptr) ? curr->left : curr->right;
			if (parent == nullptr) {    //if curr is root 
				root = child;
			}
			else if (parent->left == curr) {
				parent->left = child;
			}
			else {
				parent->right = child;
			}
			delete curr;
		}
		else {
			Node* succParent = curr;
			Node* succ = curr->right;

			while (succ->left != nullptr) {
				succParent = succ;
				succ = succ->left;
			}
			curr->book = succ->book;  //copy successor book value into curr (node to be deleted) book
			curr->res.swap(succ->res);    // move the queue along with the book
			if (succParent->left == succ) {
				succParent->left = succ->right;
			}
			else {
				succParent->right = succ->right;
			}

			delete succ;
		}

		return true;
	}
	Node* find( const string& isbn) const {
		Node* cur = root;
		while (cur && cur->book.isbn != isbn)
			cur = isbn < cur->book.isbn ? cur->left : cur->right;
		return cur;
	}
	vector<Book> getAll() const {
		vector<Book> list;
		inorder(root, list);
		return list;
	}
};
class Hashtable
{
	struct MNode { Member member; MNode* next; };
	MNode* table[101] = {};     // capacity is 101
public:
	Hashtable() = default;
	~Hashtable() {
		for (MNode* n : table)
			while (n) {
				MNode* next = n->next;
				delete n;
				n = next;
			}
	}
	Hashtable(const Hashtable&) = delete;
	Hashtable& operator=(const Hashtable&) = delete;
	Member* find(int id) {     
		//return type is a pointer
		if (id <= 0) return nullptr;
		for (MNode* n = table[id % 101]; n; n = n->next)
			if (n->member.id == id) return &n->member;
		return nullptr;
	}
	bool insert( Member m) {
		if (m.id <= 0) return false;
		if (find(m.id)) return false;
		table[m.id % 101] = new MNode{ m, table[m.id % 101] };
		return true;
	}
	bool remove(int id) {
		if (id <= 0) return false;
		int index = id % 101;
		MNode* curr = table[index];
		MNode* prev = nullptr;
		while (curr != nullptr && curr->member.id != id) {
			prev = curr;
			curr = curr->next;
		}

		if (curr == nullptr) return false; // Not found

		if (prev == nullptr) {
			table[index] = curr->next;     // Removing the first node in the bucket
		}
		else {
			prev->next = curr->next;       // Bypass curr in the middle/end
		}

		delete curr;
		return true;
	}
	vector<Member> getAll() const{
	vector<Member> list;
		for (MNode* head : table)
			for (MNode* n = head; n!=nullptr; n = n->next) 
				list.push_back(n->member);
		return list;
	}
};