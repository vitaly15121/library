#include <algorithm>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

string readText(const string& prompt) {
    cout << prompt;
    string value;
    getline(cin, value);
    return value;
}

int readNumber(const string& prompt) {
    while (cin) {
        istringstream input(readText(prompt));
        int number;
        char extra;
        if (input >> number && number >= 0 && !(input >> extra)) {
            return number;
        }
        if (cin) cout << "Введите целое число от 0.\n";
    }
    return 0;
}

class Reader {
private:
    int id;
    string name;

public:
    Reader(int id, const string& name) : id(id), name(name) {}

    int getId() const { return id; }
    const string& getName() const { return name; }
    void rename(const string& newName) { name = newName; }
};

class Book {
private:
    int id;
    string title;
    string author;
    int year;
    weak_ptr<Reader> borrower;

public:
    Book(int id, const string& title, const string& author, int year)
        : id(id), title(title), author(author), year(year) {}

    int getId() const { return id; }
    bool isAvailable() const { return borrower.expired(); }
    shared_ptr<Reader> getBorrower() const { return borrower.lock(); }

    void edit(const string& newTitle, const string& newAuthor, int newYear) {
        title = newTitle;
        author = newAuthor;
        year = newYear;
    }

    bool lendTo(const shared_ptr<Reader>& reader) {
        if (!isAvailable() || !reader) return false;
        borrower = reader;
        return true;
    }

    void returnToLibrary() { borrower.reset(); }

    void print() const {
        cout << id << ". " << title << " — " << author << ", " << year;
        if (auto reader = getBorrower()) {
            cout << " | выдана: " << reader->getName();
        } else {
            cout << " | доступна";
        }
        cout << '\n';
    }
};

class Library {
private:
    vector<unique_ptr<Book>> books;
    vector<shared_ptr<Reader>> readers;
    int nextBookId = 1;
    int nextReaderId = 1;

    Book* findBook(int id) {
        for (const auto& book : books) {
            if (book->getId() == id) return book.get();
        }
        return nullptr;
    }

    shared_ptr<Reader> findReader(int id) const {
        for (const auto& reader : readers) {
            if (reader->getId() == id) return reader;
        }
        return {};
    }

    void addBook(const string& title, const string& author, int year) {
        books.push_back(make_unique<Book>(nextBookId++, title, author, year));
    }

    void addReader(const string& name) {
        readers.push_back(make_shared<Reader>(nextReaderId++, name));
    }

    void printBooks() const {
        if (books.empty()) cout << "Книг пока нет.\n";
        for (const auto& book : books) book->print();
    }

    void printReaders() const {
        if (readers.empty()) cout << "Читателей пока нет.\n";
        for (const auto& reader : readers) {
            cout << reader->getId() << ". " << reader->getName() << '\n';
        }
    }

    void inputBook(Book* book = nullptr) {
        string title = readText("Название: ");
        string author = readText("Автор: ");
        int year = readNumber("Год издания: ");
        if (title.find_first_not_of(" \t\r") == string::npos ||
            author.find_first_not_of(" \t\r") == string::npos || year == 0) {
            cout << "Укажите название, автора и год больше нуля.\n";
            return;
        }
        if (book) {
            book->edit(title, author, year);
            cout << "Книга изменена.\n";
        } else {
            addBook(title, author, year);
            cout << "Книга добавлена.\n";
        }
    }

    void inputReader(const shared_ptr<Reader>& reader = {}) {
        string name = readText("Имя читателя: ");
        if (name.find_first_not_of(" \t\r") == string::npos) {
            cout << "Введите имя читателя.\n";
            return;
        }
        if (reader) {
            reader->rename(name);
            cout << "Имя изменено.\n";
        } else {
            addReader(name);
            cout << "Читатель добавлен.\n";
        }
    }

    void editBook() {
        printBooks();
        Book* book = findBook(readNumber("Номер книги: "));
        if (book) inputBook(book);
        else cout << "Книга не найдена.\n";
    }

    void deleteBook() {
        printBooks();
        int id = readNumber("Номер книги: ");
        auto position = find_if(books.begin(), books.end(),
            [id](const auto& book) { return book->getId() == id; });

        if (position == books.end()) {
            cout << "Книга не найдена.\n";
        } else if (!(*position)->isAvailable()) {
            cout << "Сначала оформите возврат книги.\n";
        } else {
            books.erase(position);
            cout << "Книга удалена.\n";
        }
    }

    void editReader() {
        printReaders();
        auto reader = findReader(readNumber("Номер читателя: "));
        if (reader) inputReader(reader);
        else cout << "Читатель не найден.\n";
    }

    void deleteReader() {
        printReaders();
        int id = readNumber("Номер читателя: ");
        auto position = find_if(readers.begin(), readers.end(),
            [id](const auto& reader) { return reader->getId() == id; });

        if (position == readers.end()) {
            cout << "Читатель не найден.\n";
            return;
        }
        for (const auto& book : books) {
            if (book->getBorrower() == *position) {
                cout << "Сначала оформите возврат книг читателя.\n";
                return;
            }
        }
        readers.erase(position);
        cout << "Читатель удалён.\n";
    }

    void lendBook() {
        printBooks();
        Book* book = findBook(readNumber("Номер книги: "));
        if (!book) {
            cout << "Книга не найдена.\n";
            return;
        }
        if (!book->isAvailable()) {
            cout << "Книга уже выдана.\n";
            return;
        }
        printReaders();
        auto reader = findReader(readNumber("Номер читателя: "));
        if (book->lendTo(reader)) cout << "Книга выдана.\n";
        else cout << "Читатель не найден.\n";
    }

    void returnBook() {
        printBooks();
        Book* book = findBook(readNumber("Номер книги: "));
        if (!book) {
            cout << "Книга не найдена.\n";
        } else if (book->isAvailable()) {
            cout << "Книга уже в библиотеке.\n";
        } else {
            book->returnToLibrary();
            cout << "Книга возвращена.\n";
        }
    }

    void printReaderBooks() const {
        printReaders();
        auto reader = findReader(readNumber("Номер читателя: "));
        if (!reader) {
            cout << "Читатель не найден.\n";
            return;
        }

        bool hasBooks = false;
        for (const auto& book : books) {
            if (book->getBorrower() == reader) {
                book->print();
                hasBooks = true;
            }
        }
        if (!hasBooks) cout << "У читателя нет выданных книг.\n";
    }

    void printStatistics() const {
        size_t issued = 0;
        for (const auto& book : books) {
            if (!book->isAvailable()) ++issued;
        }
        cout << "Всего книг: " << books.size() << '\n'
             << "Доступно книг: " << books.size() - issued << '\n'
             << "Выдано книг: " << issued << '\n'
             << "Всего читателей: " << readers.size() << '\n';
    }

    void bookMenu() {
        while (cin) {
            cout << "\nКниги\n"
                 << "1. Список книг\n"
                 << "2. Добавить книгу\n"
                 << "3. Изменить книгу\n"
                 << "4. Удалить книгу\n"
                 << "0. Назад\n";

            switch (readNumber("Номер пункта: ")) {
                case 1: printBooks(); break;
                case 2: inputBook(); break;
                case 3: editBook(); break;
                case 4: deleteBook(); break;
                case 0: return;
                default: cout << "Такого пункта нет.\n";
            }
        }
    }

    void readerMenu() {
        while (cin) {
            cout << "\nЧитатели\n"
                 << "1. Список читателей\n"
                 << "2. Добавить читателя\n"
                 << "3. Изменить читателя\n"
                 << "4. Удалить читателя\n"
                 << "0. Назад\n";

            switch (readNumber("Номер пункта: ")) {
                case 1: printReaders(); break;
                case 2: inputReader(); break;
                case 3: editReader(); break;
                case 4: deleteReader(); break;
                case 0: return;
                default: cout << "Такого пункта нет.\n";
            }
        }
    }

public:
    Library() {
        addBook("Капитанская дочка", "Александр Пушкин", 1836);
        addBook("Детство", "Лев Толстой", 1852);
        addBook("Белые ночи", "Фёдор Достоевский", 1848);
        addReader("Анна Иванова");
        addReader("Павел Соколов");
        books.front()->lendTo(readers.front());
    }

    void run() {
        while (cin) {
            cout << "\nБиблиотека\n"
                 << "1. Книги\n"
                 << "2. Читатели\n"
                 << "3. Выдать книгу\n"
                 << "4. Вернуть книгу\n"
                 << "5. Книги читателя\n"
                 << "6. Статистика\n"
                 << "0. Выйти\n";

            switch (readNumber("Номер пункта: ")) {
                case 1: bookMenu(); break;
                case 2: readerMenu(); break;
                case 3: lendBook(); break;
                case 4: returnBook(); break;
                case 5: printReaderBooks(); break;
                case 6: printStatistics(); break;
                case 0: return;
                default: cout << "Такого пункта нет.\n";
            }
        }
    }
};

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    Library library;
    library.run();
}

