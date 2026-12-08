#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <iomanip>
#include <vector>
#include <list>
#include <algorithm>
#include <stdexcept>
using namespace std;

const char FILE_NAME[] = "bookings.dat";
const double POPCORN = 120, DRINK = 50, SANDWICH = 100;

struct Record {
    int id, seat, type, popcorn, drink, sandwich, active;
    char name[50];
};

class BookingException : public exception {
    string message;
public:
    BookingException(const string& msg) : message(msg) {}
    const char* what() const noexcept override { return message.c_str(); }
};

template <class T>
T largerValue(T a, T b) {
    return (a > b) ? a : b;
}

template <class T>
class ResultBox {
    T value;
public:
    ResultBox(T v) : value(v) {}
    T getValue() const { return value; }
    void display() const { cout << value << endl; }
};

class Booking {
protected:
    int id, seat, popcorn, drink, sandwich;
    string name;
public:
    Booking() : id(0), seat(0), popcorn(0), drink(0), sandwich(0) {}
    Booking(int i, int s, string n, int p, int d, int sw)
        : id(i), seat(s), popcorn(p), drink(d), sandwich(sw), name(n) {}
    virtual ~Booking() {}
    virtual double bill() const = 0;
    virtual string category() const = 0;
    virtual int type() const = 0;

    Record getRecord() const {
        Record r{};
        r.id = id; r.seat = seat; r.type = type();
        r.popcorn = popcorn; r.drink = drink; r.sandwich = sandwich;
        r.active = 1;
        strncpy(r.name, name.c_str(), sizeof(r.name) - 1);
        return r;
    }

    friend ostream& operator<<(ostream& out, const Booking& b);
};

class RegularBooking : public Booking {
public:
    RegularBooking(int i, int s, string n, int p, int d, int sw)
        : Booking(i, s, n, p, d, sw) {}
    double bill() const override {
        return 200 + popcorn * POPCORN + drink * DRINK + sandwich * SANDWICH;
    }
    string category() const override { return "Regular"; }
    int type() const override { return 1; }
};

class PremiumBooking : public Booking {
public:
    PremiumBooking(int i, int s, string n, int p, int d, int sw)
        : Booking(i, s, n, p, d, sw) {}
    double bill() const override {
        return 350 + popcorn * POPCORN + drink * DRINK + sandwich * SANDWICH;
    }
    string category() const override { return "Premium"; }
    int type() const override { return 2; }
};

ostream& operator<<(ostream& out, const Booking& b) {
    out << "Booking ID: " << b.id << "\nSeat: " << b.seat
        << "\nCustomer: " << b.name << "\nCategory: " << b.category()
        << "\nPopcorn: " << b.popcorn << "\nDrinks: " << b.drink
        << "\nSandwiches: " << b.sandwich
        << "\nTotal Bill: Rs. " << fixed << setprecision(2) << b.bill();
    return out;
}

Booking* makeBooking(const Record& r) {
    if (r.type == 1)
        return new RegularBooking(r.id, r.seat, r.name, r.popcorn, r.drink, r.sandwich);
    return new PremiumBooking(r.id, r.seat, r.name, r.popcorn, r.drink, r.sandwich);
}

double calculateBill(const Record& r) {
    double ticket = (r.type == 1) ? 200 : 350;
    return ticket + r.popcorn * POPCORN + r.drink * DRINK + r.sandwich * SANDWICH;
}

void validateId(int id) {
    if (id <= 0) throw BookingException("Booking ID must be a positive number.");
}
void validateSeat(int seat) {
    if (seat < 1 || seat > 20) throw BookingException("Seat number must be between 1 and 20.");
}
void validateQuantity(int q) {
    if (q < 0 || q > 20) throw BookingException("Snack quantity must be between 0 and 20.");
}

bool idExists(int id) {
    ifstream f(FILE_NAME, ios::binary);
    Record r;
    while (f.read(reinterpret_cast<char*>(&r), sizeof(r)))
        if (r.active && r.id == id) return true;
    return false;
}

bool seatTaken(int seat, int exceptId = -1) {
    ifstream f(FILE_NAME, ios::binary);
    Record r;
    while (f.read(reinterpret_cast<char*>(&r), sizeof(r)))
        if (r.active && r.seat == seat && r.id != exceptId) return true;
    return false;
}

bool findBooking(int id, Record& r, streamoff& pos) {
    ifstream f(FILE_NAME, ios::binary);
    while (true) {
        pos = f.tellg();
        if (!f.read(reinterpret_cast<char*>(&r), sizeof(r))) break;
        if (r.active && r.id == id) return true;
    }
    return false;
}

vector<Record> loadBookings() {
    vector<Record> records;
    ifstream f(FILE_NAME, ios::binary);
    Record r;
    while (f.read(reinterpret_cast<char*>(&r), sizeof(r)))
        if (r.active) records.push_back(r);
    return records;
}

void addBooking() {
    int id, seat, type, p, d, sw;
    cout << "Booking ID: "; cin >> id;
    validateId(id);
    if (idExists(id)) throw BookingException("This booking ID already exists.");

    cout << "Seat (1-20): "; cin >> seat;
    validateSeat(seat);
    if (seatTaken(seat)) throw BookingException("This seat is already booked.");

    cout << "1. Regular (Rs.200)  2. Premium (Rs.350): "; cin >> type;
    if (type != 1 && type != 2) throw BookingException("Choose booking type 1 or 2.");

    string name;
    cout << "Customer name: "; getline(cin >> ws, name);
    if (name.empty() || name.length() >= 50)
        throw BookingException("Name must contain 1 to 49 characters.");

    cout << "Popcorn quantity: "; cin >> p; validateQuantity(p);
    cout << "Drink quantity: "; cin >> d; validateQuantity(d);
    cout << "Sandwich quantity: "; cin >> sw; validateQuantity(sw);

    Booking* b = (type == 1)
        ? static_cast<Booking*>(new RegularBooking(id, seat, name, p, d, sw))
        : static_cast<Booking*>(new PremiumBooking(id, seat, name, p, d, sw));

    Record r = b->getRecord();
    ofstream f(FILE_NAME, ios::binary | ios::app);
    if (!f) { delete b; throw BookingException("Unable to open booking data file."); }
    f.write(reinterpret_cast<char*>(&r), sizeof(r));
    f.close();
    cout << "\nBooking saved successfully.\n" << *b << endl;
    delete b;
}

void showBookings() {
    vector<Record> records = loadBookings();
    if (records.empty()) { cout << "No bookings found.\n"; return; }
    for (const Record& r : records) {
        Booking* b = makeBooking(r);
        cout << "\n" << *b << "\n-------------------------\n";
        delete b;
    }
    cout << "Total active bookings: " << records.size() << endl;
}

void searchBooking() {
    int id; Record r; streamoff pos;
    cout << "Enter booking ID: "; cin >> id;
    validateId(id);
    if (!findBooking(id, r, pos)) throw BookingException("Booking not found.");
    Booking* b = makeBooking(r);
    cout << "\n" << *b << endl;
    delete b;
}

void updateBooking() {
    int id, seat, p, d, sw; Record r; streamoff pos;
    cout << "Booking ID to update: "; cin >> id;
    validateId(id);
    if (!findBooking(id, r, pos)) throw BookingException("Booking not found.");

    cout << "New seat (1-20): "; cin >> seat;
    validateSeat(seat);
    if (seatTaken(seat, id)) throw BookingException("That seat is already booked.");
    string name;
    cout << "New customer name: "; getline(cin >> ws, name);
    if (name.empty() || name.length() >= 50)
        throw BookingException("Name must contain 1 to 49 characters.");
    cout << "Popcorn quantity: "; cin >> p; validateQuantity(p);
    cout << "Drink quantity: "; cin >> d; validateQuantity(d);
    cout << "Sandwich quantity: "; cin >> sw; validateQuantity(sw);

    r.seat = seat;
    strncpy(r.name, name.c_str(), sizeof(r.name) - 1);
    r.name[sizeof(r.name) - 1] = '\0';
    r.popcorn = p; r.drink = d; r.sandwich = sw;

    char confirm;
    cout << "Confirm update? (Y/N): "; cin >> confirm;
    if (confirm != 'Y' && confirm != 'y') { cout << "Update cancelled.\n"; return; }
    fstream f(FILE_NAME, ios::binary | ios::in | ios::out);
    if (!f) throw BookingException("Unable to open booking data file.");
    f.seekp(pos);
    f.write(reinterpret_cast<char*>(&r), sizeof(r));
    if (!f) throw BookingException("Could not update the booking record.");
    cout << "Booking updated successfully.\n";
}

void deleteBooking() {
    int id; Record r; streamoff pos;
    cout << "Booking ID to delete: "; cin >> id;
    validateId(id);
    if (!findBooking(id, r, pos)) throw BookingException("Booking not found.");
    char confirm;
    cout << "Are you sure you want to delete this booking? (Y/N): "; cin >> confirm;
    if (confirm != 'Y' && confirm != 'y') { cout << "Deletion cancelled.\n"; return; }
    r.active = 0;
    fstream f(FILE_NAME, ios::binary | ios::in | ios::out);
    if (!f) throw BookingException("Unable to open booking data file.");
    f.seekp(pos);
    f.write(reinterpret_cast<char*>(&r), sizeof(r));
    if (!f) throw BookingException("Could not delete the booking record.");
    cout << "Booking deleted successfully.\n";
}

void sortBookings() {
    vector<Record> records = loadBookings();
    if (records.empty()) { cout << "No bookings to sort.\n"; return; }
    sort(records.begin(), records.end(), [](const Record& a, const Record& b) {
        return calculateBill(a) < calculateBill(b);
    });
    cout << "\nBookings sorted by bill (low to high):\n";
    for (const Record& r : records)
        cout << "ID: " << r.id << " | Name: " << r.name
             << " | Bill: Rs. " << fixed << setprecision(2) << calculateBill(r) << endl;
}

void findWithSTL() {
    int id;
    cout << "Enter booking ID to find: "; cin >> id;
    vector<Record> records = loadBookings();
    vector<Record>::iterator it = find_if(records.begin(), records.end(),
        [id](const Record& r) { return r.id == id; });
    if (it == records.end()) cout << "Booking not found.\n";
    else cout << "Found: ID " << it->id << ", Customer: " << it->name
              << ", Seat: " << it->seat << endl;
}

void countBookingTypes() {
    vector<Record> records = loadBookings();
    int regular = count_if(records.begin(), records.end(),
        [](const Record& r) { return r.type == 1; });
    int premium = count_if(records.begin(), records.end(),
        [](const Record& r) { return r.type == 2; });
    cout << "Regular bookings: " << regular << endl;
    cout << "Premium bookings: " << premium << endl;
    cout << "Total bookings: " << records.size() << endl;
}

void showRecentList() {
    vector<Record> records = loadBookings();
    list<Record> bookingList(records.begin(), records.end());
    if (bookingList.empty()) { cout << "No bookings found.\n"; return; }
    cout << "Bookings stored in STL list:\n";
    for (const Record& r : bookingList)
        cout << "ID: " << r.id << " | " << r.name << " | Seat: " << r.seat << endl;
}

void backupFile() {
    ifstream source(FILE_NAME, ios::binary);
    if (!source) throw BookingException("No booking file found to back up.");
    ofstream target("bookings_backup.dat", ios::binary);
    if (!target) throw BookingException("Could not create backup file.");
    target << source.rdbuf();
    if (!target) throw BookingException("Backup operation failed.");
    cout << "Backup created: bookings_backup.dat\n";
}

void exportCSV() {
    vector<Record> records = loadBookings();
    ofstream out("bookings_export.csv");
    if (!out) throw BookingException("Could not create CSV file.");
    out << "BookingID,Seat,CustomerName,Category,Popcorn,Drinks,Sandwiches,TotalBill\n";
    for (const Record& r : records) {
        out << r.id << ',' << r.seat << ",\"" << r.name << "\",";
        out << (r.type == 1 ? "Regular" : "Premium") << ','
            << r.popcorn << ',' << r.drink << ',' << r.sandwich << ','
            << fixed << setprecision(2) << calculateBill(r) << '\n';
    }
    cout << "CSV exported: bookings_export.csv\n";
}

void templateDemo() {
    double a, b;
    cout << "Enter two bill amounts: "; cin >> a >> b;
    ResultBox<double> result(largerValue(a, b));
    cout << "Higher bill using function and class templates: ";
    result.display();
}

int main() {
    int choice;
    do {
        cout << "\n CINEMA SEAT ALLOCATION AND SNACK COUNTER \n";
        cout << "1. Add Booking\n2. Display All Bookings\n3. Search Booking\n";
        cout << "4. Update Booking\n5. Delete Booking\n6. Sort by Bill (vector + sort)\n";
        cout << "7. Find Booking \n8. Count Booking Types \n";
        cout << "9. Display Using STL list\n10. Create Data Backup\n";
        cout << "11. Export to CSV\n12. Template Demonstration\n13. Exit\n";
        cout << "Enter choice: ";
        if (!(cin >> choice)) {
            cin.clear(); cin.ignore(10000, '\n');
            cout << "Please enter a valid menu number.\n";
            continue;
        }
        try {
            switch (choice) {
                case 1: addBooking(); break;
                case 2: showBookings(); break;
                case 3: searchBooking(); break;
                case 4: updateBooking(); break;
                case 5: deleteBooking(); break;
                case 6: sortBookings(); break;
                case 7: findWithSTL(); break;
                case 8: countBookingTypes(); break;
                case 9: showRecentList(); break;
                case 10: backupFile(); break;
                case 11: exportCSV(); break;
                case 12: templateDemo(); break;
                case 13: cout << "Thank you for using the system.\n"; break;
                default: cout << "Invalid menu choice. Select 1 to 13.\n";
            }
        }
        catch (const BookingException& e) {
            cout << "Booking Error: " << e.what() << endl;
        }
        catch (const exception& e) {
            cout << "Error: " << e.what() << endl;
        }
    } while (choice != 13);
    return 0;
}
