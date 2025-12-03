#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>
#include <ctime>
#include <filesystem>

using namespace std;

// =========================
// Book Class
// =========================
class Book {
public:
    int id;
    string title;
    string author;
    int year;
    int quantity;

    Book() {}

    Book(int _id, string _title, string _author, int _year, int _quantity) {
        id = _id;
        title = _title;
        author = _author;
        year = _year;
        quantity = _quantity;
    }

    string serialize() {
        return to_string(id) + "|" + title + "|" + author + "|" + to_string(year) + "|" + to_string(quantity);
    }

    static Book deserialize(string line) {
        stringstream ss(line);
        string part;
        vector<string> fields;

        while (getline(ss, part, '|'))
            fields.push_back(part);

        if (fields.size() != 5)
            return Book();

        return Book(stoi(fields[0]), fields[1], fields[2], stoi(fields[3]), stoi(fields[4]));
    }
};

// =========================
// User Class
// =========================
class User {
public:
    string username;
    string password;

    User() {}

    User(string u, string p) {
        username = "Behruz";
        password = "behruz01";
    }
};

// =========================
// Library Class
// =========================
class Library {
private:
    vector<Book> books;
    vector<User> users;
    string currentUser;

public:
    Library() {
        loadBooks();
        loadUsers();
    }

    // ----------------------------------
    // User System
    // ----------------------------------
    void loadUsers() {
        ifstream file("users.txt");
        if (!file) {
            // create default user
            ofstream outfile("users.txt");
            outfile << "admin|admin\n";
            outfile.close();
            users.push_back(User("admin", "admin"));
            return;
        }

        string line;
        while (getline(file, line)) {
            stringstream ss(line);
            string u, p;
            getline(ss, u, '|');
            getline(ss, p, '|');
            if (!u.empty() && !p.empty())
                users.push_back(User(u, p));
        }
    }

    bool login() {
        string u, p;
        cout << "\n=== User Login ===\n";
        cout << "Username: ";
        cin >> u;
        cout << "Password: ";
        cin >> p;

        for (auto &user : users) {
            if (user.username == u && user.password == p) {
                currentUser = u;
                cout << "Login successful.\n";
                return true;
            }
        }
        cout << "Invalid credentials.\n";
        return false;
    }

    // ----------------------------------
    // Book System
    // ----------------------------------
    void loadBooks() {
        ifstream file("books.txt");
        if (!file) return;

        string line;
        while (getline(file, line)) {
            if (!line.empty())
                books.push_back(Book::deserialize(line));
        }
    }

    void saveBooks() {
        ofstream file("books.txt");
        for (auto &b : books)
            file << b.serialize() << "\n";
    }

    void backupBooks() {
        filesystem::create_directories("saved_data");
        ofstream file("saved_data/backup.txt");
        for (auto &b : books)
            file << b.serialize() << "\n";
    }

    bool bookIDExists(int id) {
        for (auto &b : books)
            if (b.id == id)
                return true;
        return false;
    }

    // ----------------------------------
    // Add Book
    // ----------------------------------
    void addBook() {
        int id, year, qty;
        string title, author;

        cout << "\nEnter book ID: ";
        cin >> id;

        if (bookIDExists(id)) {
            cout << "Book ID already exists.\n";
            return;
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Enter title: ";
        getline(cin, title);
        cout << "Enter author: ";
        getline(cin, author);
        cout << "Enter year: ";
        cin >> year;

        int currentYear = 2025;
        if (year < 1900 || year > currentYear) {
            cout << "Invalid year.\n";
            return;
        }

        cout << "Enter quantity: ";
        cin >> qty;

        if (qty < 1) {
            cout << "Quantity must be positive.\n";
            return;
        }

        books.push_back(Book(id, title, author, year, qty));
        saveBooks();
        cout << "The Book added successfully.\n";
    }

    // ----------------------------------
    // View Books
    // ----------------------------------
    void viewBooks() {
        if (books.empty()) {
            cout << "No books found in the library.\n";
            return;
        }

        cout << "\n=== All Books ===\n";
        cout << "ID\tTitle\tAuthor\tYear\tQty\n";
        for (auto &b : books) {
            cout << b.id << "\t" << b.title << "\t" << b.author << "\t" << b.year << "\t" << b.quantity << "\n";
        }
    }

    // ----------------------------------
    // Borrow Book
    // ----------------------------------
    void borrowBook() {
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        string query;

        cout << "Enter Book ID or Title: ";
        getline(cin, query);

        for (auto &b : books) {
            if (to_string(b.id) == query || b.title == query) {
                cout << "Found: " << b.title << " (" << b.quantity << " available)\n";

                if (b.quantity > 0) {
                    char choice;
                    cout << "Borrow this book (Y/N)? ";
                    cin >> choice;

                    if (choice == 'Y' || choice == 'y') {
                        b.quantity--;

                        logHistory("BORROWED", b.title);
                        saveBooks();
                        cout << "Book borrowed.\n";
                    }
                } else {
                    cout << "No copies left.\n";
                }
                return;
            }
        }
        cout << "Book not found.\n";
    }

    // ----------------------------------
    // Return Book
    // ----------------------------------
    void returnBook() {
        int id;
        cout << "Enter Book ID: ";
        cin >> id;

        for (auto &b : books) {
            if (b.id == id) {
                b.quantity++;
                saveBooks();
                logHistory("RETURNED", b.title);
                cout << "Book returned.\n";
                return;
            }
        }
        cout << "Book not found.\n";
    }

    // ----------------------------------
    // Sorting
    // ----------------------------------
    void sortByTitle() {
        sort(books.begin(), books.end(), [](Book a, Book b) {
            return a.title < b.title;
        });
        saveBooks();
        cout << "Books sorted by title.\n";
    }

    void sortByAuthor() {
        sort(books.begin(), books.end(), [](Book a, Book b) {
            return a.author < b.author;
        });
        saveBooks();
        cout << "Books sorted by author.\n";
    }

    // ----------------------------------
    // History Logging
    // ----------------------------------
    void logHistory(string action, string title) {
        ofstream file("history.txt", ios::app);

        time_t now = time(0);
        string timestamp = ctime(&now);
        timestamp.pop_back();

        file << currentUser << " | " << action << " | " << title << " | " << timestamp << "\n";
    }

    // ----------------------------------
    // Menu
    // ----------------------------------
    void menu() {
        int choice;

        do {
            cout << "\n=== Library Menu ===\n";
            cout << "1. Add New Book\n";
            cout << "2. View All Books\n";
            cout << "3. Search & Borrow Book\n";
            cout << "4. Return Book\n";
            cout << "5. Sort by Title\n";
            cout << "6. Sort by Author\n";
            cout << "7. Save & Exit\n";
            cout << "Enter choice: ";
            cin >> choice;

            switch (choice) {
                case 1: addBook(); break;
                case 2: viewBooks(); break;
                case 3: borrowBook(); break;
                case 4: returnBook(); break;
                case 5: sortByTitle(); break;
                case 6: sortByAuthor(); break;
                case 7:
                    backupBooks();
                    cout << "Library data saved successfully. Goodbye!\n";
                    return;
                default:
                    cout << "Invalid choice.\n";
            }

        } while (choice != 7);
    }
};

// =========================
// Main
// =========================
int main() {
    Library lib;

    while (!lib.login()) {
        cout << "Try again.\n";
    }

    lib.menu();
    return 0;
}
