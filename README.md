![Hospital Management System](docs/assets/banner.svg)

![C](https://img.shields.io/badge/language-C-5B2184) ![Windows](https://img.shields.io/badge/platform-Windows-FFCD28) ![MySQL](https://img.shields.io/badge/database-MySQL%20%2F%20MariaDB-5B2184) ![MIT](https://img.shields.io/badge/license-MIT-FFCD28)

## Contents
[What](#what-is-it) · [Why](#why) · [Who](#who-is-it-for) · [Features](#features) · [Roles](#roles-and-permissions) · [Flow](#system-flow) · [Structure](#project-structure) · [Run](#how-to-run) · [Use](#how-to-use) · [Screens](#screens) · [Troubleshooting](#troubleshooting) · [Limitations](#security-and-limitations)

## What is it
A desktop hospital management system written in C with a native Win32 interface and a MySQL or MariaDB database, styled in purple, white and yellow.

## Why
Hospitals handle connected information: patients, charts, schedules, beds and bills. This project shows how one application can keep them together while each staff member only gets the access their job needs. It is also a learning project for C GUI programming, SQL and role-based access control.

## Who is it for
- Students and instructors studying C, databases or systems analysis
- Developers who want a small Win32 + MySQL example
- A demonstration of hospital workflows (**not** for real patient data)

## Features
| Module | What it does |
|---|---|
| Patients | Registration, profiles, assigned department, doctor and nurse |
| Medical records | Diagnosis, prescription, treatment; archived, never deleted |
| Appointments | Scheduling and cancellation, blocks double booking |
| Admissions | Rooms, beds, discharge, blocks occupied beds |
| Billing and payments | Invoices, balances, automatic Paid / Partial / Unpaid |
| Departments and staff | Department and employee profiles |
| Reports | Role-filtered statistics with text export |
| Users and audit | Role-based accounts and a log of logins and changes |

The window opens maximized and **F11** toggles full screen.

## Roles and permissions
C = Create, R = Read, U = Update, D = Delete (archive for medical records). `*` = assigned or own records only.

| Module | Admin | Hosp. Admin | Doctor | Nurse | Reception | Cashier | Patient |
|---|---|---|---|---|---|---|---|
| Users | CRUD | R | - | - | - | - | - |
| Patients | CRUD | CRUD | RU | RU* | CRU | R | R* |
| Medical | CRUD | R | CRUD | CRU* | - | - | R* |
| Appointments | CRUD | CRUD | RU | R | CRUD | R | R* |
| Admissions | CRUD | CRUD | R | RU | CRU | R | - |
| Billing | CRUD | CRUD | R | - | R | CRU | R* |
| Payments | CRUD | R | - | - | - | CRU | R* |
| Departments | CRUD | CRUD | R | R | R | R | - |
| Staff | CRUD | CRUD | - | - | - | - | - |
| Audit log | R | - | - | - | - | - | - |
| Reports | CRUD | R | R | R | R | R | - |

## System flow
![System flow](docs/assets/system-flow.svg)

Typical patient journey:

![Patient journey](docs/assets/patient-journey.svg)

## Architecture
![Architecture](docs/assets/architecture.svg)

## Data model
The app checks these links itself; the database has no foreign keys.

```mermaid
erDiagram
    patients ||--o{ medical_records : has
    patients ||--o{ appointments : books
    patients ||--o{ admissions : has
    patients ||--o{ billing : receives
    billing ||--o{ payments : settled_by
```
Other tables: `users`, `departments`, `staff`, `audit_log`.

## Project structure
```
hospital-management-system/
├── src/
│   ├── main.c       window, login, menu, theme, full screen
│   ├── data.c       MySQL connection, load/save, audit
│   ├── access.c     login and permissions
│   ├── records.c    CRUD screens and validation
│   ├── reports.c    reports and export
│   └── hms.h        shared declarations
├── database/hospital.sql   schema + dummy data
├── docs/assets/            SVG diagrams
├── docs/screenshots/       feature images
├── build.bat
├── db.cfg.example
└── LICENSE
```

## How to run
Requirements: Windows, [MSYS2](https://www.msys2.org), and [XAMPP](https://www.apachefriends.org) or MySQL Server.

1. In the **MSYS2 UCRT64** terminal:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-libmariadbclient
   ```
2. Add `C:\msys64\ucrt64\bin` to your Path.
3. Start MySQL and import `database/hospital.sql` (phpMyAdmin > Import). **This resets the tables.**
4. Copy `db.cfg.example` to `db.cfg` and set your database password.
5. Run `build.bat` from the project folder.

## How to use
Demo accounts (change them before sharing a running system):

| Username | Password | Role |
|---|---|---|
| admin | admin123 | System Administrator |
| hadmin | hadmin123 | Hospital Administrator |
| doctor | doctor123 | Doctor |
| nurse | nurse123 | Nurse |
| desk | desk123 | Receptionist |
| cashier | cashier123 | Cashier |
| patient | patient123 | Patient |

- Pick a module on the left. Select a row to edit it, or fill the form and click **Add New**.
- **New user:** click **+ New User**, choose a role, then link a staff member or patient ID.
- **Payment:** enter the patient ID and matching bill ID; the balance updates automatically.
- Dates use `YYYY-MM-DD`.

## Screens
> These are **illustrative previews** drawn from the app layout and dummy data, not captures of the running program.

### Login
![Login preview](docs/screenshots/01-login.png)

### Patient management
![Patient management preview](docs/screenshots/02-patients.png)

### Medical records
![Medical records preview](docs/screenshots/03-medical-records.png)

### Appointments
![Appointments preview](docs/screenshots/04-appointments.png)

### Admissions
![Admissions preview](docs/screenshots/05-admissions.png)

### Billing
![Billing preview](docs/screenshots/06-billing.png)

### Payments
![Payments preview](docs/screenshots/07-payments.png)

### User and access control
![User and access control preview](docs/screenshots/08-user-accounts.png)

### Reports and analytics
![Reports and analytics preview](docs/screenshots/09-reports.png)

## Troubleshooting
| Message | Fix |
|---|---|
| `mysql.h: No such file or directory` | Install `libmariadbclient` (step 1) |
| `cannot open output file hms.exe` | Close the app: `taskkill /IM hms.exe /F` |
| `SSL is required` | Already disabled for local use in `data.c`; rebuild |
| `Unknown database` | Import `hospital.sql` |
| `Access denied` | Check `db.cfg` |

## Security and limitations
- Coursework only. Password hashing is basic, SSL is turned off, and data is not encrypted.
- Permissions are enforced by the app, not the database.
- Designed for one computer at a time; simultaneous editing can overwrite changes.
- Loads up to 3,000 rows per module.
- All names and records in the sample data are fictional.

## License
[MIT](LICENSE) Code Solely Created by Crystelle Villanueva
