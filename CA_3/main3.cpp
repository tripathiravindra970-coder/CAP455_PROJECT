#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <iomanip>
using namespace std;

const char FILE_NAME[] = "bookings.dat";
const double POPCORN = 120, DRINK = 50, SANDWICH = 100;

struct Record {
    int id, seat, type, popcorn, drink, sandwich, active;
    char name[50];
};

class Booking {
protected:
    int id, seat, popcorn, drink, sandwich;
    string name;
public:
    Booking() { id = seat = popcorn = drink = sandwich = 0; }
    Booking(int i, int s, string n, int p, int d, int sw) {
        id=i; seat=s; name=n; popcorn=p; drink=d; sandwich=sw;
    }
    virtual ~Booking() {}

    virtual double bill() const = 0;
    virtual string category() const = 0;
    virtual int type() const = 0;

    virtual void display() const { cout << *this << endl; }

    Record getRecord() const {
        Record r{};
        r.id=id; r.seat=seat; r.type=type();
        r.popcorn=popcorn; r.drink=drink; r.sandwich=sandwich; r.active=1;
        strcpy(r.name, name.c_str());
        return r;
    }
operator double() const { return bill(); }

    friend ostream& operator<<(ostream&, const Booking&);
    friend istream& operator>>(istream&, Booking&);
    friend bool operator==(const Booking&, const Booking&);
    friend bool operator<(const Booking&, const Booking&);
    friend bool operator!=(const Booking&, const Booking&);
};

class RegularBooking : public Booking {
public:
    RegularBooking(int i,int s,string n,int p,int d,int sw)
        : Booking(i,s,n,p,d,sw) {}
    double bill() const override {
        return 200 + popcorn*POPCORN + drink*DRINK + sandwich*SANDWICH;
    }
    string category() const override { return "Regular"; }
    int type() const override { return 1; }
};

class PremiumBooking : public Booking {
public:
    PremiumBooking(int i,int s,string n,int p,int d,int sw)
        : Booking(i,s,n,p,d,sw) {}
    double bill() const override {
        return 350 + popcorn*POPCORN + drink*DRINK + sandwich*SANDWICH;
    }
    string category() const override { return "Premium"; }
    int type() const override { return 2; }
};

ostream& operator<<(ostream& out, const Booking& b) {
    out << "ID: " << b.id << "\nSeat: " << b.seat
        << "\nName: " << b.name << "\nType: " << b.category()
        << "\nPopcorn: " << b.popcorn << "\nDrinks: " << b.drink
        << "\nSandwich: " << b.sandwich
        << "\nTotal Bill: Rs. " << fixed << setprecision(2) << b.bill();
    return out;
}
istream& operator>>(istream& in, Booking& b) {
    cout << "Enter customer name: ";
    getline(in >> ws, b.name);
    return in;
}
bool operator==(const Booking& a,const Booking& b) { return a.id==b.id; }
bool operator<(const Booking& a,const Booking& b) { return a.bill()<b.bill(); }
bool operator!=(const Booking& a,const Booking& b) { return !(a==b); }

bool idExists(int id) {
    ifstream f(FILE_NAME, ios::binary); Record r;
    while (f.read((char*)&r,sizeof(r)))
        if (r.active && r.id==id) return true;
    return false;
}
bool seatTaken(int seat,int exceptId=-1) {
    ifstream f(FILE_NAME,ios::binary); Record r;
    while (f.read((char*)&r,sizeof(r)))
        if (r.active && r.seat==seat && r.id!=exceptId) return true;
    return false;
}
bool findBooking(int id,Record& r,streamoff& pos) {
    ifstream f(FILE_NAME,ios::binary);
    while (true) {
        pos=f.tellg();
        if (!f.read((char*)&r,sizeof(r))) break;
        if (r.active && r.id==id) return true;
    }
    return false;
}
Booking* makeBooking(Record r) {
    if (r.type==1)
        return new RegularBooking(r.id,r.seat,r.name,r.popcorn,r.drink,r.sandwich);
    return new PremiumBooking(r.id,r.seat,r.name,r.popcorn,r.drink,r.sandwich);
}
void addBooking() {
    int id,seat,type,p,d,sw;
    cout << "Booking ID: "; cin >> id;
    if (id<=0 || idExists(id)) { cout << "Invalid or duplicate ID.\n"; return; }
    cout << "Seat (1-20): "; cin >> seat;
    if (seat<1 || seat>20 || seatTaken(seat)) { cout << "Seat unavailable.\n"; return; }
    cout << "1.Regular  2.Premium: "; cin >> type;
    if (type!=1 && type!=2) { cout << "Invalid category.\n"; return; }

    string name;
    cout << "Customer name: "; getline(cin>>ws,name);
    if (name.empty() || name.length()>=50) { cout << "Invalid name.\n"; return; }

    cout << "Popcorn quantity: "; cin >> p;
    cout << "Drink quantity: "; cin >> d;
    cout << "Sandwich quantity: "; cin >> sw;
    if (p<0 || d<0 || sw<0 || p>20 || d>20 || sw>20) {
        cout << "Invalid snack quantity.\n"; return;
    }

    Booking* b;
    if (type==1) b=new RegularBooking(id,seat,name,p,d,sw);
    else b=new PremiumBooking(id,seat,name,p,d,sw);

    Record r=b->getRecord();
    ofstream f(FILE_NAME,ios::binary|ios::app);
    f.write((char*)&r,sizeof(r));
    f.close();
    cout << "\nBooking saved:\n" << *b << endl;
    delete b;
}

void showBookings() {
    ifstream f(FILE_NAME,ios::binary); Record r; bool found=false;
    while (f.read((char*)&r,sizeof(r))) {
        if (r.active) {
            Booking* b=makeBooking(r);
            b->display();
            cout << "--------------------\n";
            delete b; found=true;
        }
    }
    if (!found) cout << "No bookings found.\n";
}
void searchBooking() {
    int id; Record r; streamoff pos;
    cout << "Enter booking ID: "; cin >> id;
    if (!findBooking(id,r,pos)) { cout << "Booking not found.\n"; return; }
    Booking* b=makeBooking(r);
    cout << *b << endl;
    delete b;
}

void updateBooking() {
    int id,seat,p,d,sw; Record r; streamoff pos;
    cout << "Booking ID to update: "; cin >> id;
    if (!findBooking(id,r,pos)) { cout << "Booking not found.\n"; return; }

    cout << "New seat (1-20): "; cin >> seat;
    if (seat<1 || seat>20 || seatTaken(seat,id)) {
        cout << "Seat unavailable. Update cancelled.\n"; return;
    }
    string name;
    cout << "New customer name: "; getline(cin>>ws,name);
    if (name.empty() || name.length()>=50) { cout << "Invalid name.\n"; return; }

    cout << "Popcorn quantity: "; cin >> p;
    cout << "Drink quantity: "; cin >> d;
    cout << "Sandwich quantity: "; cin >> sw;
    if (p<0 || d<0 || sw<0 || p>20 || d>20 || sw>20) {
        cout << "Invalid snack quantity.\n"; return;
    }

    r.seat=seat; strcpy(r.name,name.c_str());
    r.popcorn=p; r.drink=d; r.sandwich=sw;

    char confirm;
    cout << "Confirm update? (Y/N): "; cin >> confirm;
    if (confirm!='Y' && confirm!='y') { cout << "Update cancelled.\n"; return; }

    fstream f(FILE_NAME,ios::binary|ios::in|ios::out);
    f.seekp(pos); f.write((char*)&r,sizeof(r));
    cout << "Booking updated.\n";
}

void deleteBooking() {
    int id; Record r; streamoff pos;
    cout << "Booking ID to delete: "; cin >> id;
    if (!findBooking(id,r,pos)) { cout << "Booking not found.\n"; return; }

    char confirm;
    cout << "Confirm delete? (Y/N): "; cin >> confirm;
    if (confirm!='Y' && confirm!='y') { cout << "Deletion cancelled.\n"; return; }

    r.active=0;
    fstream f(FILE_NAME,ios::binary|ios::in|ios::out);
    f.seekp(pos); f.write((char*)&r,sizeof(r));
    cout << "Booking deleted.\n";
}
void compareBookings() {
    int id1,id2; Record r1,r2; streamoff p1,p2;
    cout << "First booking ID: "; cin >> id1;
    cout << "Second booking ID: "; cin >> id2;
    if (!findBooking(id1,r1,p1) || !findBooking(id2,r2,p2)) {
        cout << "Booking not found.\n"; return;
    }
    Booking* a=makeBooking(r1);
    Booking* b=makeBooking(r2);
    cout << "Same ID? " << ((*a==*b)?"Yes":"No") << endl;
    cout << "First bill is smaller? " << ((*a<*b)?"Yes":"No") << endl;
    cout << "Different IDs? " << ((*a!=*b)?"Yes":"No") << endl;
    double amount=*a;
    cout << "First booking bill: Rs. " << amount << endl;
    delete a; delete b;
}

void seatStatus() {
    for (int i=1;i<=20;i++)
        cout << "Seat " << i << ": " << (seatTaken(i)?"Booked":"Available") << endl;
}

int main() {
    int choice;
    do {
        cout << "\n CINEMA SEAT ALLOCATION AND SNACK COUNTER \n";
        cout << "1.Add Booking\n2.Show Bookings\n3.Search Booking\n";
        cout << "4.Update Booking\n5.Delete Booking\n6.Compare Bookings\n";
        cout << "7.Seat Status\n8.Exit\nChoice: ";
        cin >> choice;
        switch(choice) {
            case 1: addBooking(); break;
            case 2: showBookings(); break;
            case 3: searchBooking(); break;
            case 4: updateBooking(); break;
            case 5: deleteBooking(); break;
            case 6: compareBookings(); break;
            case 7: seatStatus(); break;
            case 8: cout << "Thank you!\n"; break;
            default: cout << "Invalid choice.\n";
        }
    } while(choice!=8);
    return 0;
}


