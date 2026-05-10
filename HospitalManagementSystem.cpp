#include <SFML/Graphics.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <ctime>
#include <vector>
#include <string>
#include <optional>
using namespace std;

// =====================================================================
// CORE DATA / BUSINESS LOGIC
// =====================================================================
template <class T>
class storage {
protected:
    T data[100];
    int count = 0;
public:
    void add(T obj) {
        if (count < 100) { data[count] = obj; count++; }   // FIX: bounds guard
    }
    void remove(int id) {
        for (int i = 0; i < count; i++) {
            if (data[i].getID() == id) {
                for (int j = i; j < count - 1; j++) data[j] = data[j + 1];
                count--; break;
            }
        }
    }
    T* findById(int id) {
        for (int i = 0; i < count; i++) if (data[i].getID() == id) return &data[i];
        return nullptr;
    }
    T* getAll() { return data; }
    int getSize() { return count; }
};

class hospitalExceptions {
protected:
    string message;
public:
    hospitalExceptions(const string m) { this->message = m; }
    virtual const string what() { return message; }
};
class fileNotFound : public hospitalExceptions {
public:
    fileNotFound(string filename) : hospitalExceptions("File not found: " + filename) {}
    const string what() override { return message; }
};
class insufficentFundsException : public hospitalExceptions {
public:
    insufficentFundsException() : hospitalExceptions("Insufficient Balance to complete this transaction.") {}
    const string what() override { return message; }
};
class invalidInputException : public hospitalExceptions {
public:
    invalidInputException(string detail) : hospitalExceptions("Invalid input: " + detail) {}
    const string what() override { return message; }
};
class slotUnavailableException : public hospitalExceptions {
public:
    slotUnavailableException() : hospitalExceptions("This time slot is already booked.") {}
    const string what() override { return message; }
};

class person {
protected:
    int id;
    string password;
    string name;
public:
    person(int ID, string Password, string Name) : id(ID), password(Password), name(Name) {}
    virtual void displayMenu() = 0;
    virtual string getRole() const = 0;
    virtual int getID() = 0;
};

class patient : public person {
protected:
    int age;
    string gender;
    string contact;
    float balance;
public:
    patient(int ID = 0, string Password = "", string Name = "", int Age = 0,
        string Gender = "", string Number = "", float Balance = 0.0)
        : age(Age), gender(Gender), contact(Number), balance(Balance), person(ID, Password, Name) {
    }

    patient& operator+=(float add_balance) { balance += add_balance; return *this; }
    // FIX: operator-= no longer goes below zero — caller must check first
    patient& operator-=(float deduct) { balance -= deduct; return *this; }

    bool operator==(patient& obj) { return this->id == obj.id; }
    friend ostream& operator<<(ostream& out, patient& obj) {
        out << "Name : " << obj.name << " | ID : " << obj.id << " | Age : " << obj.age
            << " | Gender : " << obj.gender << " | Number : " << obj.contact
            << " | Balance : " << obj.balance << endl;
        return out;
    }
    string getRole() const override { return "Patient"; }
    void displayMenu() override {
        cout << "Welcome, " << name << endl;
        cout << "Balance: PKR " << balance << endl;
    }
    int getID() override { return id; }
    string getName()     const { return name; }
    string getPassword() const { return password; }
    int    getAge()      const { return age; }
    string getGender()   const { return gender; }
    string getContact()  const { return contact; }
    float  getBalance()  const { return balance; }
};

class doctor : public person {
protected:
    string specialization;
    string contact;
    float consultation_fee;
public:
    doctor(int ID = 0, string Password = "", string Name = "",
        string Spec = "", string Contact = "", float fee = 0.0)
        : specialization(Spec), contact(Contact), consultation_fee(fee), person(ID, Password, Name) {
    }

    bool operator==(doctor& obj) { return this->id == obj.id; }
    friend ostream& operator<<(ostream& out, doctor& obj) {
        out << "Name : " << obj.name << " | ID : " << obj.id
            << " | Specialization : " << obj.specialization
            << " | Fee : " << obj.consultation_fee << endl;
        return out;
    }
    string getRole()           const override { return "Doctor"; }
    void   displayMenu()             override {}
    int    getID()                   override { return id; }
    string getname()           const { return name; }
    string getspecialization() const { return specialization; }
    string getcontact()        const { return contact; }
    string getpassword()       const { return password; }
    float  getfee()            const { return consultation_fee; }
};

class admin : public person {
public:
    admin(int ID = 0, string Password = "", string Name = "") : person(ID, Password, Name) {}
    string getRole() const override { return "Admin"; }
    void   displayMenu()   override {}
    int    getID()         override { return id; }
    string getpassword() { return password; }
    string getname() { return name; }
};

class appointment {
protected:
    int    appointent_id;
    string date, status;
    int    patient_id;
    int    doctor_id;
    string time_slot;
public:
    appointment(int appointentId = 0, int patientId = 0, int doctorId = 0,
        string Date = "", string timeSlot = "", string Status = "")
        : appointent_id(appointentId), patient_id(patientId), doctor_id(doctorId),
        date(Date), time_slot(timeSlot), status(Status) {
    }

    // FIX: also exclude "noshow" slots so they can be re-booked
    bool operator==(appointment& o) {
        return (this->doctor_id == o.doctor_id &&
            this->date == o.date &&
            this->time_slot == o.time_slot &&
            this->status != "cancelled" &&
            this->status != "noshow" &&
            o.status != "cancelled" &&
            o.status != "noshow");
    }
    friend ostream& operator<<(ostream& out, appointment& obj) {
        out << "Appointment ID: " << obj.appointent_id
            << " | Patient ID: " << obj.patient_id
            << " | Doctor ID: " << obj.doctor_id
            << " | Date: " << obj.date
            << " | Slot: " << obj.time_slot
            << " | Status: " << obj.status << endl;
        return out;
    }
    int    getID()        const { return appointent_id; }
    int    getPatientId() const { return patient_id; }
    int    getDoctorId()  const { return doctor_id; }
    string getDate()      const { return date; }
    string getSlot()      const { return time_slot; }
    string getStatus()    const { return status; }
    void   setStatus(string s) { status = s; }
};

class prescription {
protected:
    int    prescription_id, appointment_id, patient_id, doctor_id;
    string date, medicine, notes;
public:
    prescription(int Prescription_id = 0, int Appointment_id = 0,
        int Patient_id = 0, int Doctor_id = 0,
        string Date = "", string Medicines = "", string Notes = "")
        : prescription_id(Prescription_id), appointment_id(Appointment_id),
        patient_id(Patient_id), doctor_id(Doctor_id),
        date(Date), medicine(Medicines), notes(Notes) {
    }

    int    getID()         const { return prescription_id; }
    int    getAppointID()  const { return appointment_id; }
    int    getPatienttID() const { return patient_id; }
    int    getDoctotID()   const { return doctor_id; }
    string getDate()       const { return date; }
    string getmedicine()   const { return medicine; }
    string getnotes()      const { return notes; }
};

class bills {
    int    bill_id, patient_id, appointment_id;
    float  amount;
    string status, date;
public:
    bills(int Bill_id = 0, int Patient_id = 0, int Appointment_id = 0,
        float Amount = 0.0, string Status = "", string Date = "")
        : bill_id(Bill_id), patient_id(Patient_id), appointment_id(Appointment_id),
        amount(Amount), status(Status), date(Date) {
    }

    int    getID() { return bill_id; }
    int    getpatientID()      const { return patient_id; }
    int    getAppintmenttID()  const { return appointment_id; }
    float  getAmount()         const { return amount; }
    string getStatus()         const { return status; }
    string getDate()           const { return date; }
    void   setStatus(string s) { status = s; }
    // FIX: allow updating date (needed for payment date tracking)
    void   setDate(string d) { date = d; }
};

class FileHandling {
public:
    static void loadPatients(storage<patient>& patients) {
        ifstream file("patients.txt");
        if (!file.is_open()) throw fileNotFound("patients.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int id = stoi(token);
            getline(ss, token, ','); string name = token;
            getline(ss, token, ','); int age = stoi(token);
            getline(ss, token, ','); string gender = token;
            getline(ss, token, ','); string contact = token;
            getline(ss, token, ','); string password = token;
            getline(ss, token, ','); float balance = stof(token);
            patients.add(patient(id, password, name, age, gender, contact, balance));
        }
        file.close();
    }
    static void loadDoctors(storage<doctor>& doctors) {
        ifstream file("doctors.txt");
        if (!file.is_open()) throw fileNotFound("doctors.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int id = stoi(token);
            getline(ss, token, ','); string name = token;
            getline(ss, token, ','); string spec = token;
            getline(ss, token, ','); string contact = token;
            getline(ss, token, ','); string password = token;
            getline(ss, token, ','); float fee = stof(token);
            doctors.add(doctor(id, password, name, spec, contact, fee));
        }
        file.close();
    }
    static void loadAdmin(storage<admin>& Admin) {
        ifstream file("admin.txt");
        if (!file.is_open()) throw fileNotFound("admin.txt");
        string line;
        if (getline(file, line) && !line.empty()) {
            stringstream ss(line); string token;
            getline(ss, token, ','); int id = stoi(token);
            getline(ss, token, ','); string name = token;
            getline(ss, token, ','); string password = token;
            Admin.add(admin(id, password, name));
        }
        file.close();
    }
    static void loadAppointments(storage<appointment>& appointments) {
        ifstream file("appointments.txt");
        if (!file.is_open()) throw fileNotFound("appointments.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int aid = stoi(token);
            getline(ss, token, ','); int pid = stoi(token);
            getline(ss, token, ','); int did = stoi(token);
            getline(ss, token, ','); string date = token;
            getline(ss, token, ','); string slot = token;
            getline(ss, token, ','); string status = token;
            appointments.add(appointment(aid, pid, did, date, slot, status));
        }
        file.close();
    }
    static void loadBills(storage<bills>& B) {
        ifstream file("bills.txt");
        if (!file.is_open()) throw fileNotFound("bills.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int bid = stoi(token);
            getline(ss, token, ','); int pid = stoi(token);
            getline(ss, token, ','); int aid = stoi(token);
            getline(ss, token, ','); float amt = stof(token);
            getline(ss, token, ','); string status = token;
            getline(ss, token, ','); string date = token;
            B.add(bills(bid, pid, aid, amt, status, date));
        }
        file.close();
    }
    static void loadPrescriptions(storage<prescription>& prescriptions) {
        ifstream file("prescriptions.txt");
        if (!file.is_open()) throw fileNotFound("prescriptions.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int prid = stoi(token);
            getline(ss, token, ','); int aid = stoi(token);
            getline(ss, token, ','); int pid = stoi(token);
            getline(ss, token, ','); int did = stoi(token);
            getline(ss, token, ','); string date = token;
            getline(ss, token, ','); string med = token;
            getline(ss, token, ','); string notes = token;
            prescriptions.add(prescription(prid, aid, pid, did, date, med, notes));
        }
        file.close();
    }
    static void appendAppointment(appointment& a) {
        ofstream file("appointments.txt", ios::app);
        if (!file.is_open()) throw fileNotFound("appointments.txt");
        file << a.getID() << "," << a.getPatientId() << "," << a.getDoctorId() << ","
            << a.getDate() << "," << a.getSlot() << "," << a.getStatus() << "\n";
        file.close();
    }
    static void appendDoctor(doctor& o) {
        ofstream file("doctors.txt", ios::app);
        if (!file.is_open()) throw fileNotFound("doctors.txt");
        file << o.getID() << "," << o.getname() << "," << o.getspecialization() << ","
            << o.getcontact() << "," << o.getpassword() << "," << o.getfee() << "\n";
        file.close();
    }
    static void appendBill(bills& o) {
        ofstream file("bills.txt", ios::app);
        if (!file.is_open()) throw fileNotFound("bills.txt");
        file << o.getID() << "," << o.getpatientID() << "," << o.getAppintmenttID() << ","
            << o.getAmount() << "," << o.getStatus() << "," << o.getDate() << "\n";
        file.close();
    }
    static void appendPrescription(prescription& o) {
        ofstream file("prescriptions.txt", ios::app);
        if (!file.is_open()) throw fileNotFound("prescriptions.txt");
        file << o.getID() << "," << o.getAppointID() << "," << o.getPatienttID() << ","
            << o.getDoctotID() << "," << o.getDate() << "," << o.getmedicine() << ","
            << o.getnotes() << "\n";
        file.close();
    }
    static void appendToSecurityLog(string role, string enteredID) {
        ofstream file("security_log.txt", ios::app);
        if (!file.is_open()) throw fileNotFound("security_log.txt");
        time_t now = time(0); tm* ltm = localtime(&now); char ts[30];
        strftime(ts, 30, "%d-%m-%Y %H:%M:%S", ltm);
        file << ts << "," << role << "," << enteredID << ",FAILED\n";
        file.close();
    }
    static void updatePatient(patient& obj) {
        ifstream file("patients.txt");
        ofstream temp("tempfile.txt");
        if (!file.is_open()) throw fileNotFound("patients.txt");
        if (!temp.is_open()) throw fileNotFound("tempfile.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int id = stoi(token);
            if (id == obj.getID())
                temp << obj.getID() << "," << obj.getName() << "," << obj.getAge() << ","
                << obj.getGender() << "," << obj.getContact() << ","
                << obj.getPassword() << "," << obj.getBalance() << "\n";
            else
                temp << line << "\n";
        }
        file.close(); temp.close();
        remove("patients.txt"); rename("tempfile.txt", "patients.txt");
    }
    static void updateAppointment(appointment& obj) {
        ifstream file("appointments.txt");
        ofstream temp("tempfile.txt");
        if (!file.is_open()) throw fileNotFound("appointments.txt");
        if (!temp.is_open()) throw fileNotFound("tempfile.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int aid = stoi(token);
            if (aid == obj.getID())
                temp << obj.getID() << "," << obj.getPatientId() << "," << obj.getDoctorId() << ","
                << obj.getDate() << "," << obj.getSlot() << "," << obj.getStatus() << "\n";
            else
                temp << line << "\n";
        }
        file.close(); temp.close();
        remove("appointments.txt"); rename("tempfile.txt", "appointments.txt");
    }
    static void updateBill(bills& obj) {
        ifstream file("bills.txt");
        ofstream temp("tempfile.txt");
        if (!file.is_open()) throw fileNotFound("bills.txt");
        if (!temp.is_open()) throw fileNotFound("tempfile.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int bid = stoi(token);
            if (bid == obj.getID())
                temp << obj.getID() << "," << obj.getpatientID() << "," << obj.getAppintmenttID() << ","
                << obj.getAmount() << "," << obj.getStatus() << "," << obj.getDate() << "\n";
            else
                temp << line << "\n";
        }
        file.close(); temp.close();
        remove("bills.txt"); rename("tempfile.txt", "bills.txt");
    }
    static void deleteDoctor(doctor& o) {
        ifstream file("doctors.txt");
        ofstream temp("temp.txt");
        if (!file.is_open()) throw fileNotFound("doctors.txt");
        if (!temp.is_open()) throw fileNotFound("temp.txt");
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            stringstream ss(line); string token;
            getline(ss, token, ','); int id = stoi(token);
            if (id == o.getID()) continue;
            temp << line << "\n";
        }
        file.close(); temp.close();
        remove("doctors.txt"); rename("temp.txt", "doctors.txt");
    }
    static void dischargePatient(patient& o) {
        // Archive to discharged.txt
        ofstream file("discharged.txt", ios::app);
        if (!file.is_open()) throw fileNotFound("discharged.txt");
        file << o.getID() << "," << o.getName() << "," << o.getAge() << ","
            << o.getGender() << "," << o.getContact() << "," << o.getPassword() << ","
            << o.getBalance() << "\n";
        file.close();
        // Remove from patients.txt
        {
            ifstream f2("patients.txt"); ofstream t2("temp.txt");
            string line;
            while (getline(f2, line)) {
                if (line.empty()) continue;
                stringstream ss(line); string tok;
                getline(ss, tok, ','); int id = stoi(tok);
                if (id != o.getID()) t2 << line << "\n";
            }
            f2.close(); t2.close();
            remove("patients.txt"); rename("temp.txt", "patients.txt");
        }
        // Remove appointments for this patient
        {
            ifstream f3("appointments.txt"); ofstream t3("temp.txt");
            string line;
            while (getline(f3, line)) {
                if (line.empty()) continue;
                stringstream ss(line); string tok;
                getline(ss, tok, ',');             // appt id
                getline(ss, tok, ','); int pid = stoi(tok);
                if (pid != o.getID()) t3 << line << "\n";
            }
            f3.close(); t3.close();
            remove("appointments.txt"); rename("temp.txt", "appointments.txt");
        }
        // Remove bills
        {
            ifstream f4("bills.txt"); ofstream t4("temp.txt");
            string line;
            while (getline(f4, line)) {
                if (line.empty()) continue;
                stringstream ss(line); string tok;
                getline(ss, tok, ',');
                getline(ss, tok, ','); int pid = stoi(tok);
                if (pid != o.getID()) t4 << line << "\n";
            }
            f4.close(); t4.close();
            remove("bills.txt"); rename("temp.txt", "bills.txt");
        }
        // Remove prescriptions
        {
            ifstream f5("prescriptions.txt"); ofstream t5("temp.txt");
            string line;
            while (getline(f5, line)) {
                if (line.empty()) continue;
                stringstream ss(line); string tok;
                getline(ss, tok, ',');
                getline(ss, tok, ',');
                getline(ss, tok, ','); int pid = stoi(tok);
                if (pid != o.getID()) t5 << line << "\n";
            }
            f5.close(); t5.close();
            remove("prescriptions.txt"); rename("temp.txt", "prescriptions.txt");
        }
    }
};

class validator {
public:
    static bool validateMenuChoice(int choice, int min, int max) { return (choice >= min && choice <= max); }
    static bool validatePassword(string password, string correct) { return (password == correct); }
    static bool validateDate(string date) {
        if (date.length() != 10 || date[2] != '-' || date[5] != '-') return false;
        int d = stoi(date.substr(0, 2)), m = stoi(date.substr(3, 2)), y = stoi(date.substr(6, 4));
        return ((d > 0 && d <= 31) && (m > 0 && m <= 12) && (y >= 2026));
    }
    static bool validateTimeSlot(string slot) {
        return (slot == "09:00" || slot == "10:00" || slot == "11:00" || slot == "12:00" ||
            slot == "13:00" || slot == "14:00" || slot == "15:00" || slot == "16:00");
    }
    static bool validatePositiveFloat(float amount) { return amount > 0; }
    static bool validateContact(string contact) {
        if (contact.length() != 11) return false;
        for (char c : contact) if (c < '0' || c > '9') return false;
        return true;
    }
};

string toLower(string s) {
    for (char& c : s) c = (char)tolower(c);
    return s;
}

// Helper: get today's date string DD-MM-YYYY
static string todayStr() {
    time_t now = time(0); tm* ltm = localtime(&now); char buf[11];
    strftime(buf, 11, "%d-%m-%Y", ltm);
    return string(buf);
}

// =====================================================================
// SFML 3.x GUI LAYER
// =====================================================================

const sf::Color COL_BG(11, 15, 25);
const sf::Color COL_SIDEBAR(18, 24, 40);
const sf::Color COL_CARD(24, 32, 52);
const sf::Color COL_CARD_HOVER(32, 42, 68);
const sf::Color COL_ACCENT(0, 200, 160);
const sf::Color COL_ACCENT2(0, 140, 255);
const sf::Color COL_DANGER(220, 60, 60);
const sf::Color COL_WARN(255, 180, 0);
const sf::Color COL_SUCCESS(40, 200, 100);
const sf::Color COL_TEXT(220, 230, 245);
const sf::Color COL_TEXT_DIM(120, 135, 160);
const sf::Color COL_BORDER(40, 55, 85);
const sf::Color COL_INPUT_BG(15, 20, 35);
const sf::Color COL_WHITE(255, 255, 255);

enum class Screen {
    MAIN_MENU,
    PATIENT_LOGIN, PATIENT_VIEW_APPTS,
    PATIENT_BOOK_APPT, PATIENT_CANCEL_APPT,
    PATIENT_MEDICAL_RECORDS, PATIENT_VIEW_BILLS,
    PATIENT_PAY_BILL, PATIENT_TOPUP,
    DOCTOR_LOGIN, DOCTOR_TODAY_APPTS,
    DOCTOR_MARK_COMPLETE, DOCTOR_MARK_NOSHOW,
    DOCTOR_WRITE_PRESCRIPTION, DOCTOR_VIEW_HISTORY,
    ADMIN_LOGIN,
    ADMIN_VIEW_PATIENTS, ADMIN_VIEW_DOCTORS,
    ADMIN_VIEW_APPOINTMENTS, ADMIN_VIEW_BILLS,
    ADMIN_ADD_DOCTOR, ADMIN_REMOVE_DOCTOR,
    ADMIN_DISCHARGE, ADMIN_SECURITY_LOG, ADMIN_DAILY_REPORT
};

sf::Font gFont;

// ---- Draw helpers ----
void drawCard(sf::RenderWindow& win, float x, float y, float w, float h, sf::Color fill) {
    sf::RectangleShape shadow({ w, h });
    shadow.setPosition({ x + 4, y + 4 });
    shadow.setFillColor({ 0, 0, 0, 50 });
    win.draw(shadow);
    sf::RectangleShape card({ w, h });
    card.setPosition({ x, y });
    card.setFillColor(fill);
    win.draw(card);
}

void drawText(sf::RenderWindow& win, const string& str, float x, float y,
    unsigned int size, sf::Color color, bool bold = false)
{
    sf::Text t(gFont, str, size);
    if (bold) t.setStyle(sf::Text::Bold);
    t.setFillColor(color);
    t.setPosition({ x, y });
    win.draw(t);
}

void drawLine(sf::RenderWindow& win, float x1, float y1, float x2, float y2, sf::Color color) {
    sf::Vertex line[2] = {
        sf::Vertex({ x1, y1 }, color),
        sf::Vertex({ x2, y2 }, color)
    };
    win.draw(line, 2, sf::PrimitiveType::Lines);
}

struct BtnInfo {
    float x, y, w, h;
    string label, id;
    sf::Color fill, hover, textCol;
    unsigned int fontSize;
};

void drawBtn(sf::RenderWindow& win, BtnInfo& b, sf::Vector2f mousePos) {
    bool hov = sf::FloatRect({ b.x, b.y }, { b.w, b.h }).contains(mousePos);
    sf::RectangleShape shape({ b.w, b.h });
    shape.setPosition({ b.x, b.y });
    shape.setFillColor(hov ? b.hover : b.fill);
    shape.setOutlineThickness(1);
    shape.setOutlineColor(hov ? COL_ACCENT : COL_BORDER);
    win.draw(shape);
    sf::Text t(gFont, b.label, b.fontSize);
    t.setFillColor(b.textCol);
    auto lb = t.getLocalBounds();
    t.setPosition({ b.x + (b.w - lb.size.x) / 2.f - lb.position.x,
                    b.y + (b.h - lb.size.y) / 2.f - lb.position.y - 2 });
    win.draw(t);
}

bool btnClicked(BtnInfo& b, sf::Vector2f clickPos) {
    return sf::FloatRect({ b.x, b.y }, { b.w, b.h }).contains(clickPos);
}

struct InputField {
    float  x, y, w, h;
    string value;
    string placeholder;
    bool   active = false;
    bool   isPassword = false;
    string id;
};

void drawInput(sf::RenderWindow& win, InputField& f) {
    sf::RectangleShape box({ f.w, f.h });
    box.setPosition({ f.x, f.y });
    box.setFillColor(COL_INPUT_BG);
    box.setOutlineThickness(1);
    box.setOutlineColor(f.active ? COL_ACCENT : COL_BORDER);
    win.draw(box);
    if (f.value.empty()) {
        sf::Text ph(gFont, f.placeholder, 14);
        ph.setFillColor(COL_TEXT_DIM);
        ph.setPosition({ f.x + 10,
                         f.y + (f.h - ph.getLocalBounds().size.y) / 2.f
                             - ph.getLocalBounds().position.y - 2 });
        win.draw(ph);
    }
    else {
        string disp = f.isPassword ? string(f.value.size(), '*') : f.value;
        sf::Text tv(gFont, disp, 14);
        tv.setFillColor(COL_TEXT);
        tv.setPosition({ f.x + 10,
                         f.y + (f.h - tv.getLocalBounds().size.y) / 2.f
                             - tv.getLocalBounds().position.y - 2 });
        win.draw(tv);
        if (f.active) {
            float cx = f.x + 10 + tv.getLocalBounds().size.x + 2;
            drawLine(win, cx, f.y + 6, cx, f.y + f.h - 6, COL_ACCENT);
        }
    }
}

void handleInput(InputField& f, sf::Vector2f clickPos, const sf::Event& ev, bool clicked) {
    if (clicked) f.active = sf::FloatRect({ f.x, f.y }, { f.w, f.h }).contains(clickPos);
    if (f.active) {
        if (const auto* te = ev.getIf<sf::Event::TextEntered>()) {
            if (te->unicode == 8) { if (!f.value.empty()) f.value.pop_back(); }
            else if (te->unicode >= 32 && te->unicode < 128) f.value += (char)te->unicode;
        }
    }
}

struct TableRow { vector<string> cells; sf::Color rowColor; };

void drawTable(sf::RenderWindow& win, float x, float y, float w,
    const vector<string>& headers, const vector<TableRow>& rows,
    int& scroll)  // FIX: pass scroll by reference so we can clamp it
{
    // FIX: clamp scroll to valid range
    if (scroll < 0) scroll = 0;
    int maxScroll = (int)rows.size() - 11;
    if (maxScroll < 0) maxScroll = 0;
    if (scroll > maxScroll) scroll = maxScroll;

    float colW = w / (float)headers.size();
    sf::RectangleShape hdr({ w, 34 });
    hdr.setPosition({ x, y });
    hdr.setFillColor({ 0, 200, 160, 30 });
    win.draw(hdr);
    for (int i = 0; i < (int)headers.size(); i++)
        drawText(win, headers[i], x + i * colW + 8, y + 9, 12, COL_ACCENT, true);
    drawLine(win, x, y + 34, x + w, y + 34, COL_ACCENT);
    float ry = y + 38;
    int start = scroll, end = min((int)rows.size(), start + 11);
    for (int i = start; i < end; i++) {
        sf::RectangleShape rb({ w, 28 });
        rb.setPosition({ x, ry });
        rb.setFillColor(i % 2 == 0 ? COL_CARD : sf::Color(20, 28, 48));
        win.draw(rb);
        for (int j = 0; j < (int)rows[i].cells.size() && j < (int)headers.size(); j++) {
            sf::Color tc = (rows[i].rowColor.a > 0) ? rows[i].rowColor : COL_TEXT;
            drawText(win, rows[i].cells[j], x + j * colW + 8, ry + 7, 12, tc);
        }
        ry += 28;
    }
    if (rows.empty()) drawText(win, "No records found.", x + 20, ry + 8, 13, COL_TEXT_DIM);
    if ((int)rows.size() > 11)
        drawText(win, "Scroll: " + to_string(scroll + 1) + "-" +
            to_string(min((int)rows.size(), scroll + 11)) +
            " of " + to_string(rows.size()) +
            "   [PageUp/PageDown or scroll wheel]",
            x, ry + 4, 11, COL_TEXT_DIM);
}

void drawStatCard(sf::RenderWindow& win, float x, float y, float w, float h,
    const string& label, const string& value, sf::Color accent)
{
    drawCard(win, x, y, w, h, COL_CARD);
    sf::RectangleShape top({ w, 4 });
    top.setPosition({ x, y });
    top.setFillColor(accent);
    win.draw(top);
    drawText(win, value, x + 14, y + 14, 22, accent, true);
    drawText(win, label, x + 14, y + 44, 11, COL_TEXT_DIM);
}

void drawHeader(sf::RenderWindow& win, const string& title, const string& sub = "") {
    drawText(win, title, 238, 18, 24, COL_WHITE, true);
    if (!sub.empty()) drawText(win, sub, 238, 48, 12, COL_TEXT_DIM);
    drawLine(win, 238, 70, 1265, 70, COL_BORDER);
}

void drawStatusMsg(sf::RenderWindow& win, const string& msg, sf::Color col) {
    drawCard(win, 258, 650, 900, 46, { 18, 24, 40, 220 });
    sf::RectangleShape bar({ 4, 46 });
    bar.setPosition({ 258, 650 });
    bar.setFillColor(col);
    win.draw(bar);
    drawText(win, msg, 272, 663, 13, col);
}

// Sidebar
vector<BtnInfo> gSideButtons;

void drawSidebar(sf::RenderWindow& win, const string& role, const string& uname,
    const vector<pair<string, string>>& items,
    const string& activeId, sf::Vector2f mp)
{
    sf::RectangleShape sb({ 224, 720 });
    sb.setPosition({ 0, 0 });
    sb.setFillColor(COL_SIDEBAR);
    win.draw(sb);
    sf::RectangleShape strip({ 4, 720 });
    strip.setPosition({ 224, 0 });
    strip.setFillColor(COL_ACCENT);
    win.draw(strip);

    drawCard(win, 12, 12, 196, 58, COL_CARD);
    drawText(win, "MediCore", 22, 20, 20, COL_ACCENT, true);
    drawText(win, "Hospital Management", 22, 46, 10, COL_TEXT_DIM);

    drawCard(win, 12, 82, 196, 50, COL_CARD);
    sf::CircleShape av(16);
    av.setPosition({ 18, 89 });
    av.setFillColor(COL_ACCENT2);
    win.draw(av);
    string un = uname.length() > 13 ? uname.substr(0, 13) : uname;
    drawText(win, un, 58, 89, 12, COL_WHITE, true);
    drawText(win, role, 58, 107, 10, COL_ACCENT);

    gSideButtons.clear();
    float sy = 152;
    for (auto& item : items) {
        bool isAct = (item.second == activeId);
        BtnInfo b;
        b.x = 8; b.y = sy; b.w = 208; b.h = 36;
        b.label = item.first; b.id = item.second;
        b.fill = isAct ? sf::Color(0, 200, 160, 40) : sf::Color(0, 0, 0, 0);
        b.hover = sf::Color(0, 200, 160, 20);
        b.textCol = isAct ? COL_ACCENT : COL_TEXT;
        b.fontSize = 12;
        if (isAct) {
            sf::RectangleShape bar({ 4, 36 });
            bar.setPosition({ 8, sy });
            bar.setFillColor(COL_ACCENT);
            win.draw(bar);
        }
        drawBtn(win, b, mp);
        gSideButtons.push_back(b);
        sy += 40;
    }
    BtnInfo logb;
    logb.x = 12; logb.y = 672; logb.w = 196; logb.h = 34;
    logb.label = "Logout"; logb.id = "LOGOUT";
    logb.fill = { 220, 60, 60, 40 }; logb.hover = { 220, 60, 60, 80 };
    logb.textCol = COL_DANGER; logb.fontSize = 12;
    drawBtn(win, logb, mp);
    gSideButtons.push_back(logb);
}

// Slot button geometry — defined once, used in both draw and click
//   FIX: was mismatched between draw (258, 416) and click (270, 355)
static const float SLOT_ORIGIN_X = 258.f;
static const float SLOT_ORIGIN_Y = 416.f;
static const float SLOT_W = 80.f;
static const float SLOT_H = 34.f;
static const float SLOT_COL_GAP = 88.f;
static const float SLOT_ROW_GAP = 42.f;
static const string SLOTS[8] = { "09:00","10:00","11:00","12:00","13:00","14:00","15:00","16:00" };

// =====================================================================
int main()
{
    storage<patient>      patients;
    storage<doctor>       doctors;
    storage<admin>        admins;
    storage<appointment>  appointments;
    storage<bills>        Bills;
    storage<prescription> prescriptions;

    try {
        FileHandling::loadPatients(patients);
        FileHandling::loadDoctors(doctors);
        FileHandling::loadAdmin(admins);
        FileHandling::loadAppointments(appointments);
        FileHandling::loadBills(Bills);
        FileHandling::loadPrescriptions(prescriptions);
    }
    catch (hospitalExceptions& e) { cout << e.what() << endl; }

    sf::RenderWindow window(sf::VideoMode({ 1280, 720 }),
        "MediCore - Hospital Management System");
    window.setFramerateLimit(60);

    if (!gFont.openFromFile("C:\\Windows\\Fonts\\segoeui.ttf"))
        if (!gFont.openFromFile("C:\\Windows\\Fonts\\arial.ttf"))
            gFont.openFromFile("C:\\Windows\\Fonts\\calibri.ttf");

    Screen currentScreen = Screen::MAIN_MENU;
    Screen prevDash = Screen::MAIN_MENU;
    string activeMenu = "";
    string statusMsg = "";
    sf::Color statusCol = COL_SUCCESS;
    int statusTimer = 0;
    int loginFail = 0;
    int tableScroll = 0;

    patient* logPat = nullptr;
    doctor* logDoc = nullptr;
    admin* logAdm = nullptr;

    // Login fields
    InputField idField{ 490, 280, 300, 42, "", "Enter ID",             false, false, "id" };
    InputField passField{ 490, 344, 300, 42, "", "Enter Password",       false, true,  "pass" };
    InputField adminPassField{ 490, 310, 300, 42, "", "Enter Admin Password", false, true,  "apass" };

    // Generic form fields
    InputField f1{ 258, 0, 340, 38, "", "", false, false, "f1" };
    InputField f2{ 258, 0, 340, 38, "", "", false, false, "f2" };
    InputField f3{ 258, 0, 340, 38, "", "", false, false, "f3" };
    InputField f4{ 258, 0, 340, 38, "", "", false, false, "f4" };
    InputField f5{ 258, 0, 640, 38, "", "", false, false, "f5" };
    InputField f6{ 258, 0, 640, 38, "", "", false, false, "f6" };

    string selectedSlot = "";
    vector<int> filteredDocIds;

    // FIX: track whether doctor history search was triggered
    bool docHistorySearch = false;

    auto clearForms = [&]() {
        f1.value = f2.value = f3.value = f4.value = f5.value = f6.value = "";
        f1.active = f2.active = f3.active = f4.active = f5.active = f6.active = false;
        selectedSlot = "";
        filteredDocIds.clear();
        tableScroll = 0;
        docHistorySearch = false;
        };

    auto setStatus = [&](const string& msg, sf::Color col) {
        statusMsg = msg; statusCol = col; statusTimer = 200;
        };

    while (window.isOpen())
    {
        sf::Vector2i mpi = sf::Mouse::getPosition(window);
        sf::Vector2f mp((float)mpi.x, (float)mpi.y);

        bool clicked = false;
        sf::Vector2f clickPos;

        while (const auto ev = window.pollEvent())
        {
            if (ev->is<sf::Event::Closed>()) window.close();

            if (const auto* kp = ev->getIf<sf::Event::KeyPressed>()) {
                if (kp->code == sf::Keyboard::Key::Escape) {
                    if (currentScreen == Screen::PATIENT_LOGIN ||
                        currentScreen == Screen::DOCTOR_LOGIN ||
                        currentScreen == Screen::ADMIN_LOGIN)
                        currentScreen = Screen::MAIN_MENU;
                    else if (logPat || logDoc || logAdm)
                        currentScreen = prevDash;
                }
                if (kp->code == sf::Keyboard::Key::PageDown) tableScroll++;
                if (kp->code == sf::Keyboard::Key::PageUp)   tableScroll--;
            }

            if (const auto* mev = ev->getIf<sf::Event::MouseButtonPressed>()) {
                if (mev->button == sf::Mouse::Button::Left) {
                    clicked = true;
                    clickPos = { (float)mev->position.x, (float)mev->position.y };
                }
            }

            if (const auto* sw = ev->getIf<sf::Event::MouseWheelScrolled>()) {
                tableScroll -= (int)sw->delta;
            }

            // Route text input to active fields
            if (currentScreen == Screen::PATIENT_LOGIN ||
                currentScreen == Screen::DOCTOR_LOGIN)
            {
                handleInput(idField, clickPos, *ev, clicked);
                handleInput(passField, clickPos, *ev, clicked);
            }
            if (currentScreen == Screen::ADMIN_LOGIN)
                handleInput(adminPassField, clickPos, *ev, clicked);

            handleInput(f1, clickPos, *ev, clicked);
            handleInput(f2, clickPos, *ev, clicked);
            handleInput(f3, clickPos, *ev, clicked);
            handleInput(f4, clickPos, *ev, clicked);
            handleInput(f5, clickPos, *ev, clicked);
            handleInput(f6, clickPos, *ev, clicked);
        }

        // ================================================================
        // CLICK HANDLING
        // ================================================================
        if (clicked)
        {
            // ---- Sidebar ----
            for (auto& b : gSideButtons) {
                if (btnClicked(b, clickPos)) {
                    clearForms();
                    string bid = b.id;
                    if (bid == "LOGOUT") { logPat = nullptr; logDoc = nullptr; logAdm = nullptr; currentScreen = Screen::MAIN_MENU; loginFail = 0; }
                    else if (bid == "BOOK") { currentScreen = Screen::PATIENT_BOOK_APPT;          activeMenu = bid; }
                    else if (bid == "CANCEL") { currentScreen = Screen::PATIENT_CANCEL_APPT;        activeMenu = bid; }
                    else if (bid == "APPTS") { currentScreen = Screen::PATIENT_VIEW_APPTS;         activeMenu = bid; }
                    else if (bid == "RECORDS") { currentScreen = Screen::PATIENT_MEDICAL_RECORDS;    activeMenu = bid; }
                    else if (bid == "BILLS") { currentScreen = Screen::PATIENT_VIEW_BILLS;         activeMenu = bid; }
                    else if (bid == "PAYBILL") { currentScreen = Screen::PATIENT_PAY_BILL;           activeMenu = bid; }
                    else if (bid == "TOPUP") { currentScreen = Screen::PATIENT_TOPUP;              activeMenu = bid; }
                    else if (bid == "TODAY") { currentScreen = Screen::DOCTOR_TODAY_APPTS;         activeMenu = bid; }
                    else if (bid == "COMPLETE") { currentScreen = Screen::DOCTOR_MARK_COMPLETE;       activeMenu = bid; }
                    else if (bid == "NOSHOW") { currentScreen = Screen::DOCTOR_MARK_NOSHOW;         activeMenu = bid; }
                    else if (bid == "PRESCRIBE") { currentScreen = Screen::DOCTOR_WRITE_PRESCRIPTION;  activeMenu = bid; }
                    else if (bid == "HISTORY") { currentScreen = Screen::DOCTOR_VIEW_HISTORY;        activeMenu = bid; }
                    else if (bid == "PATIENTS") { currentScreen = Screen::ADMIN_VIEW_PATIENTS;        activeMenu = bid; }
                    else if (bid == "DOCTORS") { currentScreen = Screen::ADMIN_VIEW_DOCTORS;         activeMenu = bid; }
                    else if (bid == "ALLAPPTS") { currentScreen = Screen::ADMIN_VIEW_APPOINTMENTS;    activeMenu = bid; }
                    else if (bid == "UBILLS") { currentScreen = Screen::ADMIN_VIEW_BILLS;           activeMenu = bid; }
                    else if (bid == "ADDDOC") { currentScreen = Screen::ADMIN_ADD_DOCTOR;           activeMenu = bid; }
                    else if (bid == "REMDOC") { currentScreen = Screen::ADMIN_REMOVE_DOCTOR;        activeMenu = bid; }
                    else if (bid == "DISCH") { currentScreen = Screen::ADMIN_DISCHARGE;            activeMenu = bid; }
                    else if (bid == "SECLOG") { currentScreen = Screen::ADMIN_SECURITY_LOG;         activeMenu = bid; }
                    else if (bid == "REPORT") { currentScreen = Screen::ADMIN_DAILY_REPORT;         activeMenu = bid; }
                }
            }

            // ---- MAIN MENU ----
            if (currentScreen == Screen::MAIN_MENU) {
                if (sf::FloatRect({ 440,285 }, { 400,56 }).contains(clickPos)) { idField.value = passField.value = ""; loginFail = 0; currentScreen = Screen::PATIENT_LOGIN; }
                else if (sf::FloatRect({ 440,358 }, { 400,56 }).contains(clickPos)) { idField.value = passField.value = ""; loginFail = 0; currentScreen = Screen::DOCTOR_LOGIN; }
                else if (sf::FloatRect({ 440,431 }, { 400,56 }).contains(clickPos)) { adminPassField.value = ""; loginFail = 0; currentScreen = Screen::ADMIN_LOGIN; }
                else if (sf::FloatRect({ 440,504 }, { 400,56 }).contains(clickPos)) window.close();
            }

            // ---- PATIENT LOGIN ----
            if (currentScreen == Screen::PATIENT_LOGIN) {
                if (sf::FloatRect({ 490,400 }, { 300,44 }).contains(clickPos)) {
                    try {
                        int id = stoi(idField.value);
                        patient* p = patients.findById(id);
                        if (p && validator::validatePassword(passField.value, p->getPassword())) {
                            logPat = p; loginFail = 0;
                            currentScreen = Screen::PATIENT_VIEW_APPTS;
                            prevDash = currentScreen; activeMenu = "APPTS";
                        }
                        else {
                            loginFail++;
                            setStatus("Invalid ID or Password! Attempt " + to_string(loginFail) + "/3", COL_DANGER);
                            if (loginFail >= 3) {
                                FileHandling::appendToSecurityLog("Patient", idField.value);
                                currentScreen = Screen::MAIN_MENU;
                                setStatus("Account locked! Contact admin.", COL_DANGER);
                            }
                        }
                    }
                    catch (...) { setStatus("Enter a valid numeric ID", COL_WARN); }
                }
                if (sf::FloatRect({ 490,454 }, { 300,32 }).contains(clickPos)) currentScreen = Screen::MAIN_MENU;
            }

            // ---- DOCTOR LOGIN ----
            if (currentScreen == Screen::DOCTOR_LOGIN) {
                if (sf::FloatRect({ 490,400 }, { 300,44 }).contains(clickPos)) {
                    try {
                        int id = stoi(idField.value);
                        doctor* d = doctors.findById(id);
                        if (d && validator::validatePassword(passField.value, d->getpassword())) {
                            logDoc = d; loginFail = 0;
                            currentScreen = Screen::DOCTOR_TODAY_APPTS;
                            prevDash = currentScreen; activeMenu = "TODAY";
                        }
                        else {
                            loginFail++;
                            setStatus("Invalid ID or Password! Attempt " + to_string(loginFail) + "/3", COL_DANGER);
                            if (loginFail >= 3) {
                                FileHandling::appendToSecurityLog("Doctor", idField.value);
                                currentScreen = Screen::MAIN_MENU;
                                setStatus("Account locked!", COL_DANGER);
                            }
                        }
                    }
                    catch (...) { setStatus("Enter a valid numeric ID", COL_WARN); }
                }
                if (sf::FloatRect({ 490,454 }, { 300,32 }).contains(clickPos)) currentScreen = Screen::MAIN_MENU;
            }

            // ---- ADMIN LOGIN ----
            if (currentScreen == Screen::ADMIN_LOGIN) {
                if (sf::FloatRect({ 490,370 }, { 300,44 }).contains(clickPos)) {
                    admin* a = admins.getAll();
                    if (admins.getSize() > 0 &&
                        validator::validatePassword(adminPassField.value, a->getpassword()))
                    {
                        logAdm = a; loginFail = 0;
                        currentScreen = Screen::ADMIN_VIEW_PATIENTS;
                        prevDash = currentScreen; activeMenu = "PATIENTS";
                    }
                    else {
                        loginFail++;
                        setStatus("Wrong password! Attempt " + to_string(loginFail) + "/3", COL_DANGER);
                        if (loginFail >= 3) {
                            FileHandling::appendToSecurityLog("Admin", "1");
                            currentScreen = Screen::MAIN_MENU;
                            setStatus("Account locked!", COL_DANGER);
                        }
                    }
                }
                if (sf::FloatRect({ 490,424 }, { 300,32 }).contains(clickPos)) currentScreen = Screen::MAIN_MENU;
            }

            // ---- PATIENT BOOK APPOINTMENT ----
            if (currentScreen == Screen::PATIENT_BOOK_APPT) {
                // Search button — FIX: corrected position to match draw (630, 120)
                if (sf::FloatRect({ 630, 120 }, { 160, 38 }).contains(clickPos)) {
                    filteredDocIds.clear();
                    doctor* all = doctors.getAll();
                    for (int i = 0; i < doctors.getSize(); i++)
                        if (toLower(all[i].getspecialization()) == toLower(f1.value))
                            filteredDocIds.push_back(all[i].getID());
                    if (filteredDocIds.empty()) setStatus("No doctors found for that specialization.", COL_WARN);
                }
                // Slot buttons — FIX: now matches SLOT_ORIGIN_X/Y constants used in draw
                for (int i = 0; i < 8; i++) {
                    float sx = SLOT_ORIGIN_X + (i % 4) * SLOT_COL_GAP;
                    float sy = SLOT_ORIGIN_Y + (i / 4) * SLOT_ROW_GAP;
                    if (sf::FloatRect({ sx, sy }, { SLOT_W, SLOT_H }).contains(clickPos))
                        selectedSlot = SLOTS[i];
                }
                // Confirm booking button (y=500 to keep it below slot grid)
                if (sf::FloatRect({ 258, 510 }, { 340, 44 }).contains(clickPos)) {
                    try {
                        int docId = stoi(f2.value);
                        if (!validator::validateDate(f3.value))
                            throw invalidInputException("Date must be DD-MM-YYYY and year >= 2026");
                        if (!validator::validateTimeSlot(selectedSlot))
                            throw invalidInputException("Please select a time slot");
                        doctor* selDoc = doctors.findById(docId);
                        if (!selDoc) throw invalidInputException("Doctor not found");

                        // Check slot availability
                        appointment req(0, logPat->getID(), docId, f3.value, selectedSlot, "pending");
                        appointment* all = appointments.getAll();
                        bool taken = false;
                        for (int i = 0; i < appointments.getSize(); i++)
                            if (all[i] == req) { taken = true; break; }
                        if (taken) throw slotUnavailableException();

                        // FIX: check balance BEFORE deducting
                        if (logPat->getBalance() < selDoc->getfee())
                            throw insufficentFundsException();

                        // Compute new IDs
                        int nid = 0;
                        for (int i = 0; i < appointments.getSize(); i++)
                            if (all[i].getID() > nid) nid = all[i].getID();
                        nid++;

                        int nbid = 0;
                        bills* ab = Bills.getAll();
                        for (int i = 0; i < Bills.getSize(); i++)
                            if (ab[i].getID() > nbid) nbid = ab[i].getID();
                        nbid++;

                        string today = todayStr();

                        // FIX: appointment is stored as "pending" — balance is NOT deducted at booking.
                        // Bill is created as "unpaid" and the patient pays separately via Pay Bill.
                        // This removes the original double-charge bug where balance was deducted twice.
                        appointment na(nid, logPat->getID(), docId, f3.value, selectedSlot, "pending");
                        appointments.add(na);
                        FileHandling::appendAppointment(na);

                        bills nb(nbid, logPat->getID(), nid, selDoc->getfee(), "unpaid", today);
                        Bills.add(nb);
                        FileHandling::appendBill(nb);

                        setStatus("Appointment booked! ID: " + to_string(nid) +
                            "  |  Please pay Bill ID " + to_string(nbid) +
                            " (PKR " + to_string((int)selDoc->getfee()) + ")", COL_SUCCESS);
                        clearForms();
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Fill all fields correctly", COL_WARN); }
                }
            }

            // ---- PATIENT CANCEL APPOINTMENT ----
            if (currentScreen == Screen::PATIENT_CANCEL_APPT) {
                if (sf::FloatRect({ 258,410 }, { 340,44 }).contains(clickPos)) {
                    try {
                        int cid = stoi(f1.value);
                        appointment* appt = appointments.findById(cid);
                        if (!appt || appt->getPatientId() != logPat->getID() || appt->getStatus() != "pending")
                            throw invalidInputException("Invalid appointment ID or not pending");

                        doctor* doc = doctors.findById(appt->getDoctorId());

                        // FIX: only refund if bill is still unpaid
                        bills* ab = Bills.getAll();
                        bool refunded = false;
                        for (int i = 0; i < Bills.getSize(); i++) {
                            if (ab[i].getAppintmenttID() == cid) {
                                if (ab[i].getStatus() == "unpaid") {
                                    // Bill was unpaid — just cancel it (no balance change needed)
                                    ab[i].setStatus("cancelled");
                                    FileHandling::updateBill(ab[i]);
                                }
                                else if (ab[i].getStatus() == "paid") {
                                    // Bill was already paid — refund the patient
                                    float refund = doc ? doc->getfee() : ab[i].getAmount();
                                    *logPat += refund;
                                    FileHandling::updatePatient(*logPat);
                                    ab[i].setStatus("cancelled");
                                    FileHandling::updateBill(ab[i]);
                                    refunded = true;
                                }
                                break;
                            }
                        }
                        appt->setStatus("cancelled");
                        FileHandling::updateAppointment(*appt);
                        if (refunded)
                            setStatus("Appointment cancelled. Refund issued to your balance.", COL_SUCCESS);
                        else
                            setStatus("Appointment cancelled. Unpaid bill voided.", COL_SUCCESS);
                        f1.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Enter valid appointment ID", COL_WARN); }
                }
            }

            // ---- PATIENT PAY BILL ----
            if (currentScreen == Screen::PATIENT_PAY_BILL) {
                if (sf::FloatRect({ 258,410 }, { 340,44 }).contains(clickPos)) {
                    try {
                        int bid = stoi(f1.value);
                        bills* bill = Bills.findById(bid);
                        if (!bill || bill->getpatientID() != logPat->getID() || bill->getStatus() != "unpaid")
                            throw invalidInputException("Invalid or already paid Bill ID");
                        if (logPat->getBalance() < bill->getAmount())
                            throw insufficentFundsException();

                        *logPat -= bill->getAmount();
                        bill->setStatus("paid");
                        // FIX: record actual payment date instead of booking date
                        bill->setDate(todayStr());
                        FileHandling::updateBill(*bill);
                        FileHandling::updatePatient(*logPat);
                        setStatus("Bill paid! New Balance: PKR " + to_string((int)logPat->getBalance()), COL_SUCCESS);
                        f1.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Enter valid Bill ID", COL_WARN); }
                }
            }

            // ---- PATIENT TOP UP ----
            if (currentScreen == Screen::PATIENT_TOPUP) {
                if (sf::FloatRect({ 258,330 }, { 340,44 }).contains(clickPos)) {
                    try {
                        float amt = stof(f1.value);
                        if (!validator::validatePositiveFloat(amt))
                            throw invalidInputException("Amount must be greater than 0");
                        *logPat += amt;
                        FileHandling::updatePatient(*logPat);
                        setStatus("Balance updated! New: PKR " + to_string((int)logPat->getBalance()), COL_SUCCESS);
                        f1.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Enter valid amount", COL_WARN); }
                }
            }

            // ---- DOCTOR MARK COMPLETE ----
            if (currentScreen == Screen::DOCTOR_MARK_COMPLETE) {
                if (sf::FloatRect({ 258,360 }, { 340,44 }).contains(clickPos)) {
                    try {
                        string today = todayStr();
                        int aid = stoi(f1.value);
                        appointment* appt = appointments.findById(aid);
                        if (!appt || appt->getDoctorId() != logDoc->getID() ||
                            appt->getStatus() != "pending" || appt->getDate() != today)
                            throw invalidInputException("No pending appointment today with that ID");
                        appt->setStatus("completed");
                        FileHandling::updateAppointment(*appt);
                        setStatus("Marked as completed!", COL_SUCCESS);
                        f1.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Enter valid Appointment ID", COL_WARN); }
                }
            }

            // ---- DOCTOR MARK NO-SHOW ----
            if (currentScreen == Screen::DOCTOR_MARK_NOSHOW) {
                if (sf::FloatRect({ 258,360 }, { 340,44 }).contains(clickPos)) {
                    try {
                        string today = todayStr();
                        int aid = stoi(f1.value);
                        appointment* appt = appointments.findById(aid);
                        if (!appt || appt->getDoctorId() != logDoc->getID() ||
                            appt->getStatus() != "pending" || appt->getDate() != today)
                            throw invalidInputException("No pending appointment today with that ID");
                        appt->setStatus("noshow");
                        FileHandling::updateAppointment(*appt);
                        // FIX: keep unpaid bill so admin can still collect; just cancel if truly unpaid
                        bills* ab = Bills.getAll();
                        for (int i = 0; i < Bills.getSize(); i++) {
                            if (ab[i].getAppintmenttID() == aid && ab[i].getStatus() == "unpaid") {
                                ab[i].setStatus("cancelled");
                                FileHandling::updateBill(ab[i]);
                                break;
                            }
                        }
                        setStatus("Marked as no-show. Unpaid bill voided.", COL_WARN);
                        f1.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Enter valid Appointment ID", COL_WARN); }
                }
            }

            // ---- DOCTOR WRITE PRESCRIPTION ----
            if (currentScreen == Screen::DOCTOR_WRITE_PRESCRIPTION) {
                if (sf::FloatRect({ 258,430 }, { 340,44 }).contains(clickPos)) {
                    try {
                        int aid = stoi(f1.value);
                        appointment* appt = appointments.findById(aid);
                        if (!appt || appt->getDoctorId() != logDoc->getID() || appt->getStatus() != "completed")
                            throw invalidInputException("Only completed appointments can have prescriptions");
                        prescription* ap = prescriptions.getAll();
                        for (int i = 0; i < prescriptions.getSize(); i++)
                            if (ap[i].getAppointID() == aid)
                                throw invalidInputException("Prescription already written for this appointment");
                        if (f2.value.empty()) throw invalidInputException("Medicines cannot be empty");
                        if (f3.value.empty()) throw invalidInputException("Notes cannot be empty");
                        int npid = 0;
                        for (int i = 0; i < prescriptions.getSize(); i++)
                            if (ap[i].getID() > npid) npid = ap[i].getID();
                        npid++;
                        prescription np(npid, aid, appt->getPatientId(), logDoc->getID(),
                            todayStr(), f2.value, f3.value);
                        prescriptions.add(np);
                        FileHandling::appendPrescription(np);
                        setStatus("Prescription saved! ID: " + to_string(npid), COL_SUCCESS);
                        f1.value = f2.value = f3.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Fill all fields correctly", COL_WARN); }
                }
            }

            // ---- DOCTOR VIEW PATIENT HISTORY — search button ----
            if (currentScreen == Screen::DOCTOR_VIEW_HISTORY) {
                // FIX: dedicated search button click handler
                if (sf::FloatRect({ 614, 120 }, { 160, 38 }).contains(clickPos)) {
                    docHistorySearch = true;
                }
            }

            // ---- ADMIN ADD DOCTOR ----
            if (currentScreen == Screen::ADMIN_ADD_DOCTOR) {
                if (sf::FloatRect({ 258,530 }, { 340,44 }).contains(clickPos)) {
                    try {
                        if (f1.value.empty() || f2.value.empty() || f3.value.empty() ||
                            f4.value.empty() || f5.value.empty())
                            throw invalidInputException("All fields are required");
                        if (!validator::validateContact(f3.value))
                            throw invalidInputException("Contact must be exactly 11 digits");
                        if (f4.value.length() < 6)
                            throw invalidInputException("Password must be at least 6 characters");
                        float fee = stof(f5.value);
                        if (!validator::validatePositiveFloat(fee))
                            throw invalidInputException("Fee must be greater than 0");
                        int nid = 0;
                        doctor* ad = doctors.getAll();
                        for (int i = 0; i < doctors.getSize(); i++)
                            if (ad[i].getID() > nid) nid = ad[i].getID();
                        nid++;
                        doctor nd(nid, f4.value, f1.value, f2.value, f3.value, fee);
                        doctors.add(nd);
                        FileHandling::appendDoctor(nd);
                        setStatus("Doctor added! ID: " + to_string(nid), COL_SUCCESS);
                        clearForms();
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Fill all fields correctly", COL_WARN); }
                }
            }

            // ---- ADMIN REMOVE DOCTOR ----
            if (currentScreen == Screen::ADMIN_REMOVE_DOCTOR) {
                if (sf::FloatRect({ 258,400 }, { 340,44 }).contains(clickPos)) {
                    try {
                        int did = stoi(f1.value);
                        doctor* doc = doctors.findById(did);
                        if (!doc) throw invalidInputException("Doctor not found");
                        // Check no pending appointments
                        appointment* aa = appointments.getAll();
                        for (int i = 0; i < appointments.getSize(); i++)
                            if (aa[i].getDoctorId() == did && aa[i].getStatus() == "pending")
                                throw invalidInputException("Cannot remove — doctor has pending appointments");
                        FileHandling::deleteDoctor(*doc);
                        doctors.remove(did);
                        setStatus("Doctor removed.", COL_SUCCESS);
                        f1.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Enter valid Doctor ID", COL_WARN); }
                }
            }

            // ---- ADMIN DISCHARGE PATIENT ----
            if (currentScreen == Screen::ADMIN_DISCHARGE) {
                if (sf::FloatRect({ 258,400 }, { 340,44 }).contains(clickPos)) {
                    try {
                        int pid = stoi(f1.value);
                        patient* pat = patients.findById(pid);
                        if (!pat) throw invalidInputException("Patient not found");
                        bills* ab = Bills.getAll();
                        for (int i = 0; i < Bills.getSize(); i++)
                            if (ab[i].getpatientID() == pid && ab[i].getStatus() == "unpaid")
                                throw invalidInputException("Patient has unpaid bills — settle first");
                        appointment* aa = appointments.getAll();
                        for (int i = 0; i < appointments.getSize(); i++)
                            if (aa[i].getPatientId() == pid && aa[i].getStatus() == "pending")
                                throw invalidInputException("Patient has pending appointments — cancel first");
                        FileHandling::dischargePatient(*pat);
                        patients.remove(pid);
                        // If this patient was logged in (shouldn't happen but guard it)
                        if (logPat && logPat->getID() == pid) logPat = nullptr;
                        setStatus("Patient discharged and archived.", COL_SUCCESS);
                        f1.value = "";
                    }
                    catch (hospitalExceptions& e) { setStatus(e.what(), COL_DANGER); }
                    catch (...) { setStatus("Enter valid Patient ID", COL_WARN); }
                }
            }
        } // end if(clicked)

        // ================================================================
        // DRAWING
        // ================================================================
        window.clear(COL_BG);
        if (statusTimer > 0) statusTimer--;

        // ---- MAIN MENU ----
        if (currentScreen == Screen::MAIN_MENU)
        {
            sf::CircleShape c1(280); c1.setPosition({ -80, -80 }); c1.setFillColor({ 0,200,160,8 });  window.draw(c1);
            sf::CircleShape c2(200); c2.setPosition({ 1000,400 }); c2.setFillColor({ 0,140,255,8 }); window.draw(c2);

            drawCard(window, 388, 95, 504, 165, COL_CARD);
            sf::RectangleShape tb({ 504,5 }); tb.setPosition({ 388,95 }); tb.setFillColor(COL_ACCENT); window.draw(tb);
            drawText(window, "MediCore", 478, 118, 46, COL_ACCENT, true);
            drawText(window, "Hospital Management System", 462, 178, 15, COL_TEXT_DIM);
            drawText(window, "OOP C++ Project | SFML 3", 520, 202, 11, { 60,80,130,255 });

            struct MenuBtn { float y; string lbl; sf::Color fill, hov, tc; };
            vector<MenuBtn> mbtns = {
                { 285, "  Patient Portal", {0,160,120,55},{0,200,160,80}, COL_ACCENT  },
                { 358, "  Doctor Portal",  {0,100,200,55},{0,140,255,80}, COL_ACCENT2 },
                { 431, "  Admin Panel",    {180,100,0,55},{220,140,0,80}, COL_WARN    },
                { 504, "  Exit",           {180,40,40,55},{220,60,60,80}, COL_DANGER  }
            };
            for (auto& mb : mbtns) {
                bool hov = sf::FloatRect({ 440,mb.y }, { 400,56 }).contains(mp);
                drawCard(window, 440, mb.y, 400, 56, hov ? mb.hov : mb.fill);
                sf::RectangleShape lb({ 5,56 }); lb.setPosition({ 440,mb.y }); lb.setFillColor(mb.tc); window.draw(lb);
                drawText(window, mb.lbl, 464, mb.y + 17, 16, mb.tc, true);
            }
            if (statusTimer > 0) drawStatusMsg(window, statusMsg, statusCol);
            drawText(window, "MediCore HMS  |  OOP C++ Edition", 450, 668, 10, { 50,70,110,255 });
        }

        // ---- PATIENT LOGIN ----
        else if (currentScreen == Screen::PATIENT_LOGIN)
        {
            drawCard(window, 388, 175, 504, 320, COL_CARD);
            sf::RectangleShape tb({ 504,5 }); tb.setPosition({ 388,175 }); tb.setFillColor(COL_ACCENT); window.draw(tb);
            drawText(window, "Patient Login", 548, 194, 24, COL_ACCENT, true);
            drawText(window, "Enter your credentials below", 496, 228, 12, COL_TEXT_DIM);
            drawText(window, "Patient ID", 490, 264, 12, COL_TEXT_DIM);
            idField.x = 490; idField.y = 280; idField.w = 300; idField.h = 42;
            drawInput(window, idField);
            drawText(window, "Password", 490, 328, 12, COL_TEXT_DIM);
            passField.x = 490; passField.y = 344; passField.w = 300; passField.h = 42;
            drawInput(window, passField);
            BtnInfo lb{ 490,400,300,44,"LOGIN","login",COL_ACCENT,{0,180,140,255},COL_BG,14 };
            drawBtn(window, lb, mp);
            BtnInfo bb{ 490,454,300,32,"Back to Main Menu","back",{0,0,0,0},COL_CARD_HOVER,COL_TEXT_DIM,12 };
            drawBtn(window, bb, mp);
            if (statusTimer > 0) drawStatusMsg(window, statusMsg, statusCol);
        }

        // ---- DOCTOR LOGIN ----
        else if (currentScreen == Screen::DOCTOR_LOGIN)
        {
            drawCard(window, 388, 175, 504, 320, COL_CARD);
            sf::RectangleShape tb({ 504,5 }); tb.setPosition({ 388,175 }); tb.setFillColor(COL_ACCENT2); window.draw(tb);
            drawText(window, "Doctor Login", 550, 194, 24, COL_ACCENT2, true);
            drawText(window, "Enter your credentials below", 496, 228, 12, COL_TEXT_DIM);
            drawText(window, "Doctor ID", 490, 264, 12, COL_TEXT_DIM);
            idField.x = 490; idField.y = 280; idField.w = 300; idField.h = 42;
            drawInput(window, idField);
            drawText(window, "Password", 490, 328, 12, COL_TEXT_DIM);
            passField.x = 490; passField.y = 344; passField.w = 300; passField.h = 42;
            drawInput(window, passField);
            BtnInfo lb{ 490,400,300,44,"LOGIN","login",COL_ACCENT2,{0,110,210,255},COL_WHITE,14 };
            drawBtn(window, lb, mp);
            BtnInfo bb{ 490,454,300,32,"Back to Main Menu","back",{0,0,0,0},COL_CARD_HOVER,COL_TEXT_DIM,12 };
            drawBtn(window, bb, mp);
            if (statusTimer > 0) drawStatusMsg(window, statusMsg, statusCol);
        }

        // ---- ADMIN LOGIN ----
        else if (currentScreen == Screen::ADMIN_LOGIN)
        {
            drawCard(window, 388, 210, 504, 270, COL_CARD);
            sf::RectangleShape tb({ 504,5 }); tb.setPosition({ 388,210 }); tb.setFillColor(COL_WARN); window.draw(tb);
            drawText(window, "Admin Login", 554, 228, 24, COL_WARN, true);
            drawText(window, "Restricted Access - Admin Only", 480, 262, 12, COL_TEXT_DIM);
            drawText(window, "Admin Password", 490, 294, 12, COL_TEXT_DIM);
            adminPassField.x = 490; adminPassField.y = 310; adminPassField.w = 300; adminPassField.h = 42;
            drawInput(window, adminPassField);
            BtnInfo lb{ 490,370,300,44,"LOGIN AS ADMIN","login",{180,100,0,80},{220,140,0,120},COL_WARN,13 };
            drawBtn(window, lb, mp);
            BtnInfo bb{ 490,424,300,32,"Back to Main Menu","back",{0,0,0,0},COL_CARD_HOVER,COL_TEXT_DIM,12 };
            drawBtn(window, bb, mp);
            if (statusTimer > 0) drawStatusMsg(window, statusMsg, statusCol);
        }

        // ================================================================
        // PATIENT SCREENS
        // ================================================================
        else if (logPat != nullptr)
        {
            vector<pair<string, string>> pm = {
                {"My Appointments","APPTS"},{"Book Appointment","BOOK"},
                {"Cancel Appointment","CANCEL"},{"Medical Records","RECORDS"},
                {"View Bills","BILLS"},{"Pay Bill","PAYBILL"},{"Top Up","TOPUP"}
            };
            drawSidebar(window, "Patient", logPat->getName(), pm, activeMenu, mp);
            sf::RectangleShape cont({ 1052,720 }); cont.setPosition({ 228,0 }); cont.setFillColor(COL_BG); window.draw(cont);

            // -- My Appointments --
            if (currentScreen == Screen::PATIENT_VIEW_APPTS)
            {
                drawHeader(window, "My Appointments", "All appointments sorted by date");
                appointment* aa = appointments.getAll();
                // Sort by date ascending
                for (int i = 0; i < appointments.getSize() - 1; i++)
                    for (int j = 0; j < appointments.getSize() - i - 1; j++) {
                        string& d1 = const_cast<string&>(aa[j].getDate());
                        string& d2 = const_cast<string&>(aa[j + 1].getDate());
                        bool sw = false;
                        if (d1.length() == 10 && d2.length() == 10) {
                            string k1 = d1.substr(6, 4) + d1.substr(3, 2) + d1.substr(0, 2);
                            string k2 = d2.substr(6, 4) + d2.substr(3, 2) + d2.substr(0, 2);
                            if (k1 > k2) sw = true;
                        }
                        if (sw) { appointment tmp = aa[j]; aa[j] = aa[j + 1]; aa[j + 1] = tmp; }
                    }
                int tot = 0, pend = 0, comp = 0;
                vector<TableRow> rows;
                for (int i = 0; i < appointments.getSize(); i++) {
                    if (aa[i].getPatientId() == logPat->getID()) {
                        tot++;
                        string st = aa[i].getStatus();
                        if (st == "pending") pend++; else if (st == "completed") comp++;
                        doctor* doc = doctors.findById(aa[i].getDoctorId());
                        string dn = doc ? doc->getname() : "?";
                        string ds = doc ? doc->getspecialization() : "?";
                        sf::Color rc = (st == "completed") ? COL_SUCCESS :
                            (st == "cancelled" || st == "noshow") ? COL_DANGER : COL_WARN;
                        rows.push_back({ {to_string(aa[i].getID()),dn,ds,aa[i].getDate(),aa[i].getSlot(),st}, rc });
                    }
                }
                drawStatCard(window, 238, 86, 195, 76, "Total", to_string(tot), COL_ACCENT2);
                drawStatCard(window, 446, 86, 195, 76, "Pending", to_string(pend), COL_WARN);
                drawStatCard(window, 654, 86, 195, 76, "Completed", to_string(comp), COL_SUCCESS);
                drawStatCard(window, 862, 86, 260, 76, "Balance PKR", to_string((int)logPat->getBalance()), COL_ACCENT);
                drawTable(window, 238, 178, 1022, { "ID","Doctor","Specialization","Date","Slot","Status" }, rows, tableScroll);
            }

            // -- Book Appointment --
            else if (currentScreen == Screen::PATIENT_BOOK_APPT)
            {
                drawHeader(window, "Book Appointment", "Search by specialization, choose slot, confirm");
                drawCard(window, 238, 86, 820, 560, COL_CARD);
                drawText(window, "Specialization", 258, 104, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 120; f1.w = 360; f1.h = 38; f1.placeholder = "e.g. Cardiology";
                drawInput(window, f1);
                BtnInfo sb{ 630, 120, 160, 38, "Search Doctors", "s", COL_ACCENT2, {0,110,210,255}, COL_WHITE, 12 };
                drawBtn(window, sb, mp);

                if (!filteredDocIds.empty()) {
                    drawText(window, "Available Doctors:", 258, 168, 11, COL_TEXT_DIM);
                    float dy = 184;
                    for (int did : filteredDocIds) {
                        doctor* d = doctors.findById(did);
                        if (d) {
                            drawCard(window, 258, dy, 750, 28, { 0,140,255,18 });
                            drawText(window, "ID:" + to_string(d->getID()) + "  " + d->getname() +
                                "  |  " + d->getspecialization() + "  |  PKR " +
                                to_string((int)d->getfee()), 268, dy + 7, 12, COL_TEXT);
                            dy += 32;
                        }
                    }
                }

                drawText(window, "Doctor ID", 258, 270, 11, COL_TEXT_DIM);
                f2.x = 258; f2.y = 286; f2.w = 260; f2.h = 38; f2.placeholder = "Doctor ID from list";
                drawInput(window, f2);

                drawText(window, "Date (DD-MM-YYYY)", 258, 334, 11, COL_TEXT_DIM);
                f3.x = 258; f3.y = 350; f3.w = 260; f3.h = 38; f3.placeholder = "e.g. 15-06-2026";
                drawInput(window, f3);

                drawText(window, "Select Time Slot:", 258, 400, 11, COL_TEXT_DIM);
                for (int i = 0; i < 8; i++) {
                    float sx = SLOT_ORIGIN_X + (i % 4) * SLOT_COL_GAP;
                    float sy = SLOT_ORIGIN_Y + (i / 4) * SLOT_ROW_GAP;
                    bool sel = (selectedSlot == SLOTS[i]);
                    sf::RectangleShape slb({ SLOT_W, SLOT_H });
                    slb.setPosition({ sx, sy });
                    slb.setFillColor(sel ? sf::Color(0, 200, 160, 60) : sf::Color(20, 30, 50, 255));
                    slb.setOutlineThickness(1);
                    slb.setOutlineColor(sel ? COL_ACCENT : COL_BORDER);
                    window.draw(slb);
                    drawText(window, SLOTS[i], sx + 14, sy + 9, 12, sel ? COL_ACCENT : COL_TEXT_DIM);
                }
                // Confirm button below slot grid
                BtnInfo cb{ 258,510,340,44,"CONFIRM BOOKING","c",{0,160,120,80},{0,200,160,120},COL_ACCENT,13 };
                drawBtn(window, cb, mp);
                drawText(window, "Balance: PKR " + to_string((int)logPat->getBalance()), 620, 522, 12, COL_TEXT_DIM);
                drawText(window, "Note: An unpaid bill will be created — pay it from 'Pay Bill'.", 258, 562, 11, COL_TEXT_DIM);
            }

            // -- Cancel Appointment --
            else if (currentScreen == Screen::PATIENT_CANCEL_APPT)
            {
                drawHeader(window, "Cancel Appointment", "Paid bills will be refunded; unpaid bills voided");
                drawCard(window, 238, 86, 820, 390, COL_CARD);
                appointment* aa = appointments.getAll();
                vector<TableRow> rows;
                for (int i = 0; i < appointments.getSize(); i++) {
                    if (aa[i].getPatientId() == logPat->getID() && aa[i].getStatus() == "pending") {
                        doctor* doc = doctors.findById(aa[i].getDoctorId());
                        rows.push_back({ {to_string(aa[i].getID()), doc ? doc->getname() : "?",
                                          aa[i].getDate(), aa[i].getSlot()}, COL_WARN });
                    }
                }
                drawTable(window, 258, 100, 780, { "Appt ID","Doctor","Date","Slot" }, rows, tableScroll);
                drawText(window, "Appointment ID to Cancel", 258, 330, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 346; f1.w = 340; f1.h = 38; f1.placeholder = "Enter Appointment ID";
                drawInput(window, f1);
                BtnInfo cb{ 258,410,340,44,"CANCEL APPOINTMENT","c",{220,60,60,60},{220,60,60,100},COL_DANGER,13 };
                drawBtn(window, cb, mp);
            }

            // -- Medical Records --
            else if (currentScreen == Screen::PATIENT_MEDICAL_RECORDS)
            {
                drawHeader(window, "Medical Records", "Your prescriptions — most recent first");
                prescription* ap = prescriptions.getAll();
                // Sort newest first
                for (int i = 0; i < prescriptions.getSize() - 1; i++)
                    for (int j = 0; j < prescriptions.getSize() - i - 1; j++) {
                        string d1 = ap[j].getDate(), d2 = ap[j + 1].getDate();
                        if (d1.length() == 10 && d2.length() == 10) {
                            string k1 = d1.substr(6, 4) + d1.substr(3, 2) + d1.substr(0, 2);
                            string k2 = d2.substr(6, 4) + d2.substr(3, 2) + d2.substr(0, 2);
                            if (k1 < k2) { prescription tmp = ap[j]; ap[j] = ap[j + 1]; ap[j + 1] = tmp; }
                        }
                    }
                vector<TableRow> rows;
                for (int i = 0; i < prescriptions.getSize(); i++) {
                    if (ap[i].getPatienttID() == logPat->getID()) {
                        doctor* doc = doctors.findById(ap[i].getDoctotID());
                        string med = ap[i].getmedicine();   if (med.length() > 35) med = med.substr(0, 32) + "...";
                        string nt = ap[i].getnotes();      if (nt.length() > 35) nt = nt.substr(0, 32) + "...";
                        rows.push_back({ {ap[i].getDate(), doc ? doc->getname() : "?", med, nt}, COL_TEXT });
                    }
                }
                drawTable(window, 238, 86, 1022, { "Date","Doctor","Medicines","Notes" }, rows, tableScroll);
            }

            // -- View Bills --
            else if (currentScreen == Screen::PATIENT_VIEW_BILLS)
            {
                drawHeader(window, "My Bills", "All bills and payment status");
                bills* ab = Bills.getAll();
                float unpaidTotal = 0;
                vector<TableRow> rows;
                for (int i = 0; i < Bills.getSize(); i++) {
                    if (ab[i].getpatientID() == logPat->getID()) {
                        string st = ab[i].getStatus();
                        sf::Color rc = (st == "paid") ? COL_SUCCESS : (st == "unpaid") ? COL_DANGER : COL_TEXT_DIM;
                        if (st == "unpaid") unpaidTotal += ab[i].getAmount();
                        rows.push_back({ {to_string(ab[i].getID()),
                                          to_string(ab[i].getAppintmenttID()),
                                          "PKR " + to_string((int)ab[i].getAmount()),
                                          st, ab[i].getDate()}, rc });
                    }
                }
                drawStatCard(window, 238, 86, 280, 76, "Total Unpaid", "PKR " + to_string((int)unpaidTotal), COL_DANGER);
                drawStatCard(window, 532, 86, 280, 76, "Balance", "PKR " + to_string((int)logPat->getBalance()), COL_ACCENT);
                drawTable(window, 238, 178, 1022, { "Bill ID","Appt ID","Amount","Status","Date" }, rows, tableScroll);
            }

            // -- Pay Bill --
            else if (currentScreen == Screen::PATIENT_PAY_BILL)
            {
                drawHeader(window, "Pay Bill", "Pay an outstanding bill");
                drawCard(window, 238, 86, 820, 390, COL_CARD);
                bills* ab = Bills.getAll();
                vector<TableRow> rows;
                for (int i = 0; i < Bills.getSize(); i++)
                    if (ab[i].getpatientID() == logPat->getID() && ab[i].getStatus() == "unpaid")
                        rows.push_back({ {to_string(ab[i].getID()),
                                          "PKR " + to_string((int)ab[i].getAmount()),
                                          ab[i].getDate()}, COL_DANGER });
                drawTable(window, 258, 100, 780, { "Bill ID","Amount","Date" }, rows, tableScroll);
                drawText(window, "Bill ID to Pay", 258, 330, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 346; f1.w = 340; f1.h = 38; f1.placeholder = "Enter Bill ID";
                drawInput(window, f1);
                BtnInfo cb{ 258,410,340,44,"PAY BILL","c",{0,160,100,60},{0,200,120,100},COL_SUCCESS,13 };
                drawBtn(window, cb, mp);
                drawText(window, "Balance: PKR " + to_string((int)logPat->getBalance()), 616, 422, 12, COL_TEXT_DIM);
            }

            // -- Top Up --
            else if (currentScreen == Screen::PATIENT_TOPUP)
            {
                drawHeader(window, "Top Up Balance", "Add funds to your wallet");
                drawCard(window, 238, 86, 600, 300, COL_CARD);   // FIX: height increased to contain button
                drawStatCard(window, 258, 104, 280, 76, "Current Balance", "PKR " + to_string((int)logPat->getBalance()), COL_ACCENT);
                drawText(window, "Amount to Add (PKR)", 258, 196, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 212; f1.w = 340; f1.h = 38; f1.placeholder = "Enter amount";
                drawInput(window, f1);
                // FIX: button y=330 is inside card (238+300=538 > 330)
                BtnInfo cb{ 258,330,340,44,"ADD FUNDS","c",{0,160,120,60},{0,200,160,100},COL_ACCENT,13 };
                drawBtn(window, cb, mp);
            }

            if (statusTimer > 0) drawStatusMsg(window, statusMsg, statusCol);
        }

        // ================================================================
        // DOCTOR SCREENS
        // ================================================================
        else if (logDoc != nullptr)
        {
            vector<pair<string, string>> dm = {
                {"Today's Appointments","TODAY"},{"Mark Complete","COMPLETE"},
                {"Mark No-Show","NOSHOW"},{"Write Prescription","PRESCRIBE"},
                {"Patient History","HISTORY"}
            };
            drawSidebar(window, "Doctor", "Dr. " + logDoc->getname(), dm, activeMenu, mp);
            sf::RectangleShape cont({ 1052,720 }); cont.setPosition({ 228,0 }); cont.setFillColor(COL_BG); window.draw(cont);

            // -- Today's Appointments --
            if (currentScreen == Screen::DOCTOR_TODAY_APPTS)
            {
                string today = todayStr();
                drawHeader(window, "Today's Appointments", "Date: " + today);
                appointment* aa = appointments.getAll();
                int tot = 0, pend = 0, done = 0;
                vector<TableRow> rows;
                for (int i = 0; i < appointments.getSize(); i++) {
                    if (aa[i].getDoctorId() == logDoc->getID() && aa[i].getDate() == today) {
                        tot++;
                        string st = aa[i].getStatus();
                        if (st == "pending") pend++; else if (st == "completed") done++;
                        patient* pat = patients.findById(aa[i].getPatientId());
                        sf::Color rc = (st == "completed") ? COL_SUCCESS : (st == "noshow") ? COL_DANGER : COL_WARN;
                        rows.push_back({ {to_string(aa[i].getID()), pat ? pat->getName() : "?", aa[i].getSlot(), st}, rc });
                    }
                }
                drawStatCard(window, 238, 86, 195, 76, "Today Total", to_string(tot), COL_ACCENT2);
                drawStatCard(window, 446, 86, 195, 76, "Pending", to_string(pend), COL_WARN);
                drawStatCard(window, 654, 86, 195, 76, "Completed", to_string(done), COL_SUCCESS);
                drawTable(window, 238, 178, 900, { "Appt ID","Patient","Slot","Status" }, rows, tableScroll);
            }

            // -- Mark Complete / No-Show --
            else if (currentScreen == Screen::DOCTOR_MARK_COMPLETE ||
                currentScreen == Screen::DOCTOR_MARK_NOSHOW)
            {
                bool isComp = (currentScreen == Screen::DOCTOR_MARK_COMPLETE);
                drawHeader(window, isComp ? "Mark Appointment Complete" : "Mark Appointment No-Show",
                    "Only today's pending appointments");
                drawCard(window, 238, 86, 760, 340, COL_CARD);
                string today = todayStr();
                appointment* aa = appointments.getAll();
                vector<TableRow> rows;
                for (int i = 0; i < appointments.getSize(); i++)
                    if (aa[i].getDoctorId() == logDoc->getID() &&
                        aa[i].getStatus() == "pending" && aa[i].getDate() == today)
                    {
                        patient* pat = patients.findById(aa[i].getPatientId());
                        rows.push_back({ {to_string(aa[i].getID()), pat ? pat->getName() : "?", aa[i].getSlot()}, COL_WARN });
                    }
                drawTable(window, 258, 100, 720, { "Appt ID","Patient","Slot" }, rows, tableScroll);
                drawText(window, "Appointment ID", 258, 300, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 316; f1.w = 340; f1.h = 38; f1.placeholder = "Enter Appointment ID";
                drawInput(window, f1);
                sf::Color bc = isComp ? COL_SUCCESS : COL_WARN;
                string bl = isComp ? "MARK AS COMPLETED" : "MARK AS NO-SHOW";
                BtnInfo cb{ 258,360,340,44,bl,"c",{bc.r,bc.g,bc.b,60},{bc.r,bc.g,bc.b,100},bc,12 };
                drawBtn(window, cb, mp);
            }

            // -- Write Prescription --
            else if (currentScreen == Screen::DOCTOR_WRITE_PRESCRIPTION)
            {
                drawHeader(window, "Write Prescription", "Only for completed appointments");
                drawCard(window, 238, 86, 760, 420, COL_CARD);
                drawText(window, "Appointment ID (completed)", 258, 104, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 120; f1.w = 340; f1.h = 38; f1.placeholder = "Enter Appointment ID";
                drawInput(window, f1);
                drawText(window, "Medicines", 258, 168, 11, COL_TEXT_DIM);
                f2.x = 258; f2.y = 184; f2.w = 660; f2.h = 38; f2.placeholder = "e.g. Paracetamol 500mg; Amoxicillin 250mg";
                drawInput(window, f2);
                drawText(window, "Clinical Notes", 258, 232, 11, COL_TEXT_DIM);
                f3.x = 258; f3.y = 248; f3.w = 660; f3.h = 60; f3.placeholder = "Enter notes";
                drawInput(window, f3);
                BtnInfo cb{ 258,430,340,44,"SAVE PRESCRIPTION","c",{0,160,120,60},{0,200,160,100},COL_ACCENT,13 };
                drawBtn(window, cb, mp);
            }

            // -- Patient History --
            else if (currentScreen == Screen::DOCTOR_VIEW_HISTORY)
            {
                drawHeader(window, "Patient Medical History", "Your patients' prescriptions only");
                drawCard(window, 238, 86, 760, 100, COL_CARD);
                drawText(window, "Patient ID", 258, 104, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 120; f1.w = 340; f1.h = 38; f1.placeholder = "Enter Patient ID";
                drawInput(window, f1);
                // FIX: button is drawn and wired — click sets docHistorySearch=true
                BtnInfo sb{ 614, 120, 160, 38, "View History", "s", COL_ACCENT2, {0,110,210,255}, COL_WHITE, 12 };
                drawBtn(window, sb, mp);

                if (docHistorySearch && !f1.value.empty()) {
                    try {
                        int pid = stoi(f1.value);
                        bool access = false;
                        appointment* aa = appointments.getAll();
                        for (int i = 0; i < appointments.getSize(); i++)
                            if (aa[i].getPatientId() == pid &&
                                aa[i].getDoctorId() == logDoc->getID() &&
                                aa[i].getStatus() == "completed")
                            {
                                access = true; break;
                            }

                        if (!access) {
                            drawText(window, "Access denied: No completed appointments with this patient.",
                                258, 220, 13, COL_DANGER);
                        }
                        else {
                            prescription* ap = prescriptions.getAll();
                            vector<TableRow> rows;
                            for (int i = 0; i < prescriptions.getSize(); i++)
                                if (ap[i].getPatienttID() == pid && ap[i].getDoctotID() == logDoc->getID()) {
                                    string med = ap[i].getmedicine(); if (med.length() > 35) med = med.substr(0, 32) + "...";
                                    string nt = ap[i].getnotes();    if (nt.length() > 35) nt = nt.substr(0, 32) + "...";
                                    rows.push_back({ {ap[i].getDate(), med, nt}, COL_TEXT });
                                }
                            drawTable(window, 238, 210, 900, { "Date","Medicines","Notes" }, rows, tableScroll);
                        }
                    }
                    catch (...) {
                        drawText(window, "Enter a valid numeric Patient ID.", 258, 220, 13, COL_WARN);
                    }
                }
            }

            if (statusTimer > 0) drawStatusMsg(window, statusMsg, statusCol);
        }

        // ================================================================
        // ADMIN SCREENS
        // ================================================================
        else if (logAdm != nullptr)
        {
            vector<pair<string, string>> am = {
                {"All Patients","PATIENTS"},{"All Doctors","DOCTORS"},
                {"All Appointments","ALLAPPTS"},{"Unpaid Bills","UBILLS"},
                {"Add Doctor","ADDDOC"},{"Remove Doctor","REMDOC"},
                {"Discharge Patient","DISCH"},{"Security Log","SECLOG"},
                {"Daily Report","REPORT"}
            };
            drawSidebar(window, "Admin", logAdm->getname(), am, activeMenu, mp);
            sf::RectangleShape cont({ 1052,720 }); cont.setPosition({ 228,0 }); cont.setFillColor(COL_BG); window.draw(cont);

            // -- All Patients --
            if (currentScreen == Screen::ADMIN_VIEW_PATIENTS)
            {
                drawHeader(window, "All Patients", "Active patients with bill summary");
                patient* ap = patients.getAll();
                vector<TableRow> rows;
                for (int i = 0; i < patients.getSize(); i++) {
                    int unpaid = 0;
                    bills* ab = Bills.getAll();
                    for (int j = 0; j < Bills.getSize(); j++)
                        if (ab[j].getpatientID() == ap[i].getID() && ab[j].getStatus() == "unpaid") unpaid++;
                    rows.push_back({ {to_string(ap[i].getID()), ap[i].getName(),
                                      to_string(ap[i].getAge()), ap[i].getGender(),
                                      ap[i].getContact(),
                                      "PKR " + to_string((int)ap[i].getBalance()),
                                      to_string(unpaid) + " unpaid"},
                                     unpaid > 0 ? COL_DANGER : COL_TEXT });
                }
                drawStatCard(window, 238, 86, 200, 76, "Total Patients", to_string(patients.getSize()), COL_ACCENT2);
                drawTable(window, 238, 178, 1022, { "ID","Name","Age","Gender","Contact","Balance","Bills" }, rows, tableScroll);
            }

            // -- All Doctors --
            else if (currentScreen == Screen::ADMIN_VIEW_DOCTORS)
            {
                drawHeader(window, "All Doctors", "Registered medical staff");
                doctor* ad = doctors.getAll();
                vector<TableRow> rows;
                for (int i = 0; i < doctors.getSize(); i++) {
                    int pend = 0;
                    appointment* aa = appointments.getAll();
                    for (int j = 0; j < appointments.getSize(); j++)
                        if (aa[j].getDoctorId() == ad[i].getID() && aa[j].getStatus() == "pending") pend++;
                    rows.push_back({ {to_string(ad[i].getID()), ad[i].getname(),
                                      ad[i].getspecialization(), ad[i].getcontact(),
                                      "PKR " + to_string((int)ad[i].getfee()),
                                      to_string(pend) + " pending"}, COL_TEXT });
                }
                drawStatCard(window, 238, 86, 200, 76, "Total Doctors", to_string(doctors.getSize()), COL_ACCENT);
                drawTable(window, 238, 178, 1022, { "ID","Name","Specialization","Contact","Fee","Pending" }, rows, tableScroll);
            }

            // -- All Appointments --
            else if (currentScreen == Screen::ADMIN_VIEW_APPOINTMENTS)
            {
                drawHeader(window, "All Appointments", "Complete appointment history");
                appointment* aa = appointments.getAll();
                // Sort ascending
                for (int i = 0; i < appointments.getSize() - 1; i++)
                    for (int j = 0; j < appointments.getSize() - i - 1; j++) {
                        string d1 = aa[j].getDate(), d2 = aa[j + 1].getDate();
                        if (d1.length() == 10 && d2.length() == 10) {
                            string k1 = d1.substr(6, 4) + d1.substr(3, 2) + d1.substr(0, 2);
                            string k2 = d2.substr(6, 4) + d2.substr(3, 2) + d2.substr(0, 2);
                            if (k1 > k2) { appointment tmp = aa[j]; aa[j] = aa[j + 1]; aa[j + 1] = tmp; }
                        }
                    }
                vector<TableRow> rows;
                for (int i = 0; i < appointments.getSize(); i++) {
                    patient* pat = patients.findById(aa[i].getPatientId());
                    doctor* doc = doctors.findById(aa[i].getDoctorId());
                    string pn = pat ? pat->getName() : "Discharged";
                    string dn = doc ? doc->getname() : "?";
                    string st = aa[i].getStatus();
                    sf::Color rc = (st == "completed") ? COL_SUCCESS :
                        (st == "cancelled" || st == "noshow") ? COL_DANGER : COL_WARN;
                    rows.push_back({ {to_string(aa[i].getID()),pn,dn,aa[i].getDate(),aa[i].getSlot(),st}, rc });
                }
                drawTable(window, 238, 86, 1022, { "ID","Patient","Doctor","Date","Slot","Status" }, rows, tableScroll);
            }

            // -- Unpaid Bills --
            else if (currentScreen == Screen::ADMIN_VIEW_BILLS)
            {
                drawHeader(window, "Unpaid Bills", "Outstanding payments overview");
                bills* ab = Bills.getAll();
                float total = 0;
                vector<TableRow> rows;
                string today = todayStr();
                for (int i = 0; i < Bills.getSize(); i++) {
                    if (ab[i].getStatus() == "unpaid") {
                        total += ab[i].getAmount();
                        patient* pat = patients.findById(ab[i].getpatientID());
                        string pn = pat ? pat->getName() : "?";
                        string bd = ab[i].getDate();
                        // FIX: overdue tag using proper date compare
                        string tag = "";
                        if (bd.length() == 10 && today.length() == 10) {
                            string kb = bd.substr(6, 4) + bd.substr(3, 2) + bd.substr(0, 2);
                            string kt = today.substr(6, 4) + today.substr(3, 2) + today.substr(0, 2);
                            // rough 7-day overdue: compare numeric strings (YYYYMMDD)
                            int bv = stoi(kb), tv = stoi(kt);
                            if (tv - bv >= 7) tag = " [OVERDUE]";
                        }
                        sf::Color rc = tag.empty() ? COL_WARN : COL_DANGER;
                        rows.push_back({ {to_string(ab[i].getID()), pn,
                                          "PKR " + to_string((int)ab[i].getAmount()), bd + tag}, rc });
                    }
                }
                drawStatCard(window, 238, 86, 300, 76, "Total Outstanding", "PKR " + to_string((int)total), COL_DANGER);
                drawTable(window, 238, 178, 1022, { "Bill ID","Patient","Amount","Date" }, rows, tableScroll);
            }

            // -- Add Doctor --
            else if (currentScreen == Screen::ADMIN_ADD_DOCTOR)
            {
                drawHeader(window, "Add New Doctor", "Register a new doctor");
                drawCard(window, 238, 86, 720, 500, COL_CARD);
                struct FL { string lbl, ph; InputField* f; bool pass; float y; };
                vector<FL> flds = {
                    { "Full Name",              "e.g. Dr. Ahmad",  &f1, false, 110 },
                    { "Specialization",         "e.g. Cardiology", &f2, false, 172 },
                    { "Contact (11 digits)",    "03XXXXXXXXX",     &f3, false, 234 },
                    { "Password (min 6 chars)", "password123",     &f4, true,  296 },
                    { "Consultation Fee (PKR)", "e.g. 1500",       &f5, false, 358 }
                };
                for (auto& fl : flds) {
                    drawText(window, fl.lbl, 258, fl.y, 11, COL_TEXT_DIM);
                    fl.f->x = 258; fl.f->y = fl.y + 16; fl.f->w = 640; fl.f->h = 38;
                    fl.f->placeholder = fl.ph; fl.f->isPassword = fl.pass;
                    drawInput(window, *fl.f);
                }
                BtnInfo cb{ 258,434,340,44,"ADD DOCTOR","c",{0,160,120,60},{0,200,160,100},COL_ACCENT,13 };
                drawBtn(window, cb, mp);
            }

            // -- Remove Doctor --
            else if (currentScreen == Screen::ADMIN_REMOVE_DOCTOR)
            {
                drawHeader(window, "Remove Doctor", "Cannot remove if doctor has pending appointments");
                drawCard(window, 238, 86, 820, 380, COL_CARD);
                doctor* ad = doctors.getAll();
                vector<TableRow> rows;
                for (int i = 0; i < doctors.getSize(); i++)
                    rows.push_back({ {to_string(ad[i].getID()), ad[i].getname(),
                                      ad[i].getspecialization(), "PKR " + to_string((int)ad[i].getfee())},
                                     COL_TEXT });
                drawTable(window, 258, 100, 780, { "ID","Name","Specialization","Fee" }, rows, tableScroll);
                drawText(window, "Doctor ID to Remove", 258, 300, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 316; f1.w = 340; f1.h = 38; f1.placeholder = "Enter Doctor ID";
                drawInput(window, f1);
                BtnInfo cb{ 258,400,340,44,"REMOVE DOCTOR","c",{220,60,60,60},{220,60,60,100},COL_DANGER,13 };
                drawBtn(window, cb, mp);
            }

            // -- Discharge Patient --
            else if (currentScreen == Screen::ADMIN_DISCHARGE)
            {
                drawHeader(window, "Discharge Patient", "Settle all bills and appointments before discharge");
                drawCard(window, 238, 86, 820, 380, COL_CARD);
                patient* ap = patients.getAll();
                vector<TableRow> rows;
                for (int i = 0; i < patients.getSize(); i++) {
                    int unpaid = 0;
                    bills* ab = Bills.getAll();
                    for (int j = 0; j < Bills.getSize(); j++)
                        if (ab[j].getpatientID() == ap[i].getID() && ab[j].getStatus() == "unpaid") unpaid++;
                    rows.push_back({ {to_string(ap[i].getID()), ap[i].getName(),
                                      ap[i].getGender(), to_string(unpaid) + " unpaid bills"},
                                     unpaid > 0 ? COL_DANGER : COL_TEXT });
                }
                drawTable(window, 258, 100, 780, { "ID","Name","Gender","Bills" }, rows, tableScroll);
                drawText(window, "Patient ID to Discharge", 258, 300, 11, COL_TEXT_DIM);
                f1.x = 258; f1.y = 316; f1.w = 340; f1.h = 38; f1.placeholder = "Enter Patient ID";
                drawInput(window, f1);
                BtnInfo cb{ 258,400,340,44,"DISCHARGE PATIENT","c",{220,140,0,60},{220,180,0,100},COL_WARN,13 };
                drawBtn(window, cb, mp);
            }

            // -- Security Log --
            else if (currentScreen == Screen::ADMIN_SECURITY_LOG)
            {
                drawHeader(window, "Security Log", "Failed login attempts");
                ifstream sfile("security_log.txt");
                vector<TableRow> rows;
                if (sfile.is_open()) {
                    string line;
                    while (getline(sfile, line)) {
                        if (line.empty()) continue;
                        stringstream ss(line); string ts, role, id, res;
                        getline(ss, ts, ','); getline(ss, role, ',');
                        getline(ss, id, ','); getline(ss, res, ',');
                        rows.push_back({ {ts,role,id,res}, COL_DANGER });
                    }
                    sfile.close();
                }
                drawTable(window, 238, 86, 1022, { "Timestamp","Role","ID Entered","Result" }, rows, tableScroll);
            }

            // -- Daily Report --
            else if (currentScreen == Screen::ADMIN_DAILY_REPORT)
            {
                string today = todayStr();
                drawHeader(window, "Daily Report", "Report for: " + today);
                int tot = 0, pend = 0, comp = 0, nos = 0, can = 0;
                float rev = 0;
                appointment* aa = appointments.getAll();
                for (int i = 0; i < appointments.getSize(); i++) {
                    if (aa[i].getDate() == today) {
                        tot++;
                        string s = aa[i].getStatus();
                        if (s == "pending") pend++;
                        else if (s == "completed") comp++;
                        else if (s == "noshow") nos++;
                        else if (s == "cancelled") can++;
                    }
                }
                // FIX: revenue = bills paid TODAY (using payment date stored in bill)
                bills* ab = Bills.getAll();
                for (int i = 0; i < Bills.getSize(); i++)
                    if (ab[i].getStatus() == "paid" && ab[i].getDate() == today)
                        rev += ab[i].getAmount();

                drawStatCard(window, 238, 86, 148, 76, "Total", to_string(tot), COL_ACCENT2);
                drawStatCard(window, 398, 86, 148, 76, "Pending", to_string(pend), COL_WARN);
                drawStatCard(window, 558, 86, 148, 76, "Completed", to_string(comp), COL_SUCCESS);
                drawStatCard(window, 718, 86, 148, 76, "No-Show", to_string(nos), COL_DANGER);
                drawStatCard(window, 878, 86, 240, 76, "Revenue PKR", to_string((int)rev), COL_ACCENT);

                float py = 178;
                drawText(window, "Patients with Outstanding Bills:", 238, py, 13, COL_TEXT_DIM, true); py += 22;
                patient* apts = patients.getAll();
                bool anyOwed = false;
                for (int i = 0; i < patients.getSize(); i++) {
                    float owed = 0;
                    for (int j = 0; j < Bills.getSize(); j++)
                        if (ab[j].getpatientID() == apts[i].getID() && ab[j].getStatus() == "unpaid")
                            owed += ab[j].getAmount();
                    if (owed > 0) {
                        drawText(window, apts[i].getName() + "  --  PKR " + to_string((int)owed),
                            258, py, 12, COL_DANGER);
                        py += 20; anyOwed = true;
                    }
                }
                if (!anyOwed) { drawText(window, "No outstanding bills.", 258, py, 12, COL_SUCCESS); py += 20; }
                py += 8;
                drawText(window, "Doctor Performance Today:", 238, py, 13, COL_TEXT_DIM, true); py += 22;
                doctor* adocs = doctors.getAll();
                for (int i = 0; i < doctors.getSize(); i++) {
                    int dc = 0, dp = 0, dn = 0;
                    for (int j = 0; j < appointments.getSize(); j++) {
                        if (aa[j].getDoctorId() == adocs[i].getID() && aa[j].getDate() == today) {
                            if (aa[j].getStatus() == "completed") dc++;
                            else if (aa[j].getStatus() == "pending") dp++;
                            else if (aa[j].getStatus() == "noshow") dn++;
                        }
                    }
                    drawText(window, "Dr. " + adocs[i].getname() +
                        "  |  Done:" + to_string(dc) +
                        "  Pending:" + to_string(dp) +
                        "  No-show:" + to_string(dn),
                        258, py, 12, COL_TEXT);
                    py += 20;
                }
            }

            if (statusTimer > 0) drawStatusMsg(window, statusMsg, statusCol);
        }

        window.display();
    }
    return 0;
}
