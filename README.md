# MediCore Hospital Management System

A desktop hospital management system built in **C++ with SFML 3**, developed as an OOP course project. It covers patient flow from booking to discharge, with separate portals for patients, doctors, and admin all backed by flat-file storage.

## Features

**Patient Portal**
- Book appointments by searching doctors via specialization
- View, cancel, and track appointment history
- Pay bills and top up wallet balance
- View medical records and prescriptions

**Doctor Portal**
- View today's scheduled appointments
- Mark appointments as completed or no-show
- Write prescriptions for completed appointments
- View patient history (only own patients)

**Admin Panel**
- Add and remove doctors
- View all patients, doctors, appointments, and unpaid bills
- Discharge patients (archives all their data)
- Security log of failed login attempts
- Daily report with revenue and doctor performance

---

## Project Structure

```
MediCore/
 main.cpp               # Full source logic + SFML GUI
 patients.txt           # Patient records
 doctors.txt            # Doctor records
 admin.txt              # Admin credentials
 appointments.txt       # Appointment history
 bills.txt              # Billing records
 prescriptions.txt      # Prescription records
 security_log.txt       # Failed login log (auto-created)
 discharged.txt         # Archived discharged patients (auto-created)
```

All data is stored in plain comma-separated `.txt` files no database needed.

---

## Getting Started

### Requirements

- C++17 or later
- [SFML 3.x](https://www.sfml-dev.org/download/) (linked at compile time)

### Build (MinGW example)

```bash
g++ main.cpp -o MediCore.exe -lsfml-graphics -lsfml-window -lsfml-system -std=c++17
```

Or set up a Visual Studio / Code::Blocks project and link the SFML libraries manually.

### Running

1. Place all `.txt` data files in the **same directory** as the executable
2. Run `MediCore.exe`
3. Log in using the credentials below

---

## Dummy Data — Login Credentials

### Patients

| ID | Name | Password | Balance |
|----|------|----------|---------|
| 1 | Ali Hassan | `pass123` | PKR 5,000 |
| 2 | Sara Khan | `sara456` | PKR 8,500 |
| 3 | Ahmed Raza | `ahmed789` | PKR 3,200 |
| 4 | Fatima Malik | `fatima321` | PKR 12,000 |
| 5 | Usman Tariq | `usman654` | PKR 1,500 |

### Doctors

| ID | Name | Specialization | Password |
|----|------|----------------|----------|
| 101 | Dr. Ayesha Siddiqui | Cardiology | `doc101` |
| 102 | Dr. Bilal Chaudhry | Neurology | `doc102` |
| 103 | Dr. Nadia Iqbal | Dermatology | `doc103` |
| 104 | Dr. Kamran Malik | Orthopedics | `doc104` |
| 105 | Dr. Sana Javed | Pediatrics | `doc105` |

### Admin

| Password |
|----------|
| `admin123` |

---

## Data File Formats

Each file uses comma-separated values, one record per line.

**patients.txt**
```
id,name,age,gender,contact,password,balance
```

**doctors.txt**
```
id,name,specialization,contact,password,fee
```

**admin.txt**
```
id,name,password
```

**appointments.txt**
```
id,patient_id,doctor_id,date(DD-MM-YYYY),time_slot,status
```
Status values: `pending` / `completed` / `cancelled` / `noshow`

**bills.txt**
```
id,patient_id,appointment_id,amount,status,date
```
Status values: `unpaid` / `paid` / `cancelled`

**prescriptions.txt**
```
id,appointment_id,patient_id,doctor_id,date,medicines,notes
```

---

## OOP Concepts Used

| Concept | Where |
|---------|-------|
| Inheritance | `patient`, `doctor`, `admin` → `person` |
| Abstract class / pure virtual | `person::displayMenu()`, `person::getRole()` |
| Templates | `storage<T>` generic container |
| Operator overloading | `+=` / `-=` on patient balance, `==` on appointment/patient/doctor |
| Exception handling | Custom hierarchy: `hospitalExceptions` → `fileNotFound`, `insufficentFundsException`, `invalidInputException`, `slotUnavailableException` |
| File I/O | `FileHandling` static class handles all reads, writes, and in-place updates |
| Friend functions | `operator<<` for patient, doctor, appointment |

---

## Known Limitations

- Storage is capped at 100 records per entity (fixed array in `storage<T>`)
- No encryption on passwords plain text in files
- Font loading is Windows-only by default; change the path in `main()` for Linux/macOS
- Single-admin system; only one admin record is read from `admin.txt`

---

## Controls

| Input | Action |
|-------|--------|
| Click | Navigate, select, submit |
| PageUp / PageDown | Scroll tables |
| Mouse wheel | Scroll tables |
| Escape | Go back to previous screen |

---

## License

This project was built for academic purposes. Feel free to use or modify it.
