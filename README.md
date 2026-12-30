![Library Management System](docs/assets/banner.svg)

![C](https://img.shields.io/badge/language-C-00838F) ![Windows](https://img.shields.io/badge/platform-Windows-4DD0E1) ![MySQL](https://img.shields.io/badge/database-MySQL%20%2F%20MariaDB-00838F) ![MIT](https://img.shields.io/badge/license-MIT-4DD0E1)

## Contents
[What](#what-is-it) · [Why](#why) · [Who](#who-is-it-for) · [Features](#features) · [Roles](#roles-and-permissions) · [Flow](#system-flow) · [Structure](#project-structure) · [Run](#how-to-run) · [Use](#how-to-use) · [Screens](#screens) · [Troubleshooting](#troubleshooting) · [Limitations](#security-and-limitations)

## What is it
A desktop library management system written in C with a native Win32 interface and a MySQL or MariaDB database.

## Why
A library has to keep track of connected things: books, members, loans, reservations and fines. This project shows how one application can keep them together while each user only gets the access their role needs. It is also a learning project for C GUI programming, SQL and role-based access control.

## Who is it for
- Students and instructors studying C, databases or systems analysis
- Developers who want a small Win32 + MySQL example
- A demonstration of library workflows

## Features
| Module | What it does |
|---|---|
| Catalog | Books with ISBN, author, category, publisher, copies and condition; archive and restore |
| Members | Registration, contact details, activation, login creation |
| Borrowing | Issue, return and renew, with loan limit and availability checks |
| Reservations | Request, approve, reject and cancel, with a pickup notice |
| Fines and payments | Automatic overdue fines, partial payments, adjust and waive |
| Lookups | Categories, authors and publishers |
| Reports | Totals, top books, top members, overdue, monthly loans, collections |
| Administration | Sign-up approval, users, settings, backup and audit log |

Every list has a search box and **Export CSV**. The window opens maximized and you are signed out after 10 minutes of inactivity.

## Roles and permissions
V = View, A = Add, E = Edit. `*` = own records only.

| Module | Admin / IT | Librarian | Assistant | Member |
|---|---|---|---|---|
| Catalog | V A E, archive | V A E, archive | V | V, reserve |
| Members | V A E, activate | V A E, activate | V, register | own profile: contact, password |
| Borrowing | issue, return, renew | issue, return, renew | issue, return, renew | V* |
| Reservations | record, approve, reject, cancel | record, approve, reject, cancel | record, cancel | V*, cancel |
| Fines | create, pay, adjust, waive | create, pay, adjust, waive | V, pay | V* |
| Categories, authors, publishers | V A E, remove | V A E, remove | - | - |
| Reports | V | V | - | - |
| Users | full control | - | - | - |
| Settings and backup | V E, backup | - | - | - |
| Audit log | V | - | - | - |

## System flow
![System flow](docs/assets/system-flow.svg)

Typical borrowing journey:

![Borrowing journey](docs/assets/borrowing-journey.svg)

## Architecture
![Architecture](docs/assets/architecture.svg)

## Data model
Books have foreign keys to authors, categories and publishers. The app manages the other links itself.

```mermaid
erDiagram
    authors ||--o{ books : writes
    categories ||--o{ books : groups
    publishers ||--o{ books : prints
    users ||--o| members : "signs in as"
    books ||--o{ loans : "lent in"
    members ||--o{ loans : borrows
    books ||--o{ reservations : "held by"
    members ||--o{ reservations : requests
    loans ||--o{ fines : causes
    members ||--o{ fines : owes
    fines ||--o{ payments : "settled by"
```
Other tables: `settings`, `audit`.

## Project structure
```
LMS/
├── main.c        window, home page, login, sign-up, theme
├── db.c          connection, schema, queries, login
├── modules.c     screens, actions and role levels
├── reports.c     reports, CSV export, backup
├── lms.h         shared declarations
├── lms_db.sql    schema + sample data
├── START.bat     build and run
├── docs/assets/        SVG diagrams
├── docs/screenshots/   feature images
└── LICENSE
```

## How to run
Requirements: Windows, [MSYS2](https://www.msys2.org) in `C:\msys64`, and [XAMPP](https://www.apachefriends.org) or MySQL Server.

1. In the **MSYS2 UCRT64** terminal:
   ```bash
   pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-libmariadbclient
   ```
2. Start Apache and MySQL in XAMPP.
3. Open `http://localhost/phpmyadmin`, click **Import**, choose `lms_db.sql`, then **Go**. **This resets `lms_db`.**
4. If MySQL `root` has a password, set the `LMS_DB_PASS` environment variable.
5. Close any running LMS window, then double-click `START.bat`.

## How to use
Demo accounts from the sample data (change them before sharing a running system):

| Username | Password | Role |
|---|---|---|
| admin | admin123 | Administrator / IT |
| librarian | lib123 | Librarian |
| assistant | assist123 | Library Assistant |
| member | member123 | Library Member / Student |

- Pick a module on the left. Select a row before using **Edit**, **Return**, **Pay** and similar buttons.
- **New sign-up:** an admin opens **Users**, selects the `PENDING` row and clicks **Approve**.
- **Member login for a registered member:** open **Members**, select the row and click **Create login**.
- **Borrow a book:** **Borrowing > Issue**, then enter the Book ID and Member ID.
- **Settings:** loan period (14 days), fine per day (5) and maximum loans (3) can be changed.

## Screens
> These are **illustrative previews** drawn from the app layout and sample data, not captures of the running program.

### Home page
![Home page preview](docs/screenshots/01-home.png)

### Login
![Login preview](docs/screenshots/02-login.png)

### Create account
![Create account preview](docs/screenshots/03-sign-up.png)

### Catalog
![Catalog preview](docs/screenshots/04-catalog.png)

### Members
![Members preview](docs/screenshots/05-members.png)

### Borrowing
![Borrowing preview](docs/screenshots/06-borrowing.png)

### Reservations
![Reservations preview](docs/screenshots/07-reservations.png)

### Fines and payments
![Fines and payments preview](docs/screenshots/08-fines.png)

### User approval
![User approval preview](docs/screenshots/09-users.png)

### Reports
![Reports preview](docs/screenshots/10-reports.png)

### Member view
![Member view preview](docs/screenshots/11-member-view.png)

## Troubleshooting
| Problem | Fix |
|---|---|
| `mysql.h: No such file or directory` | Install `libmariadbclient` (step 1) |
| `cannot open output file lms.exe` | Close the app: `taskkill /IM lms.exe /F` |
| `Database error: Can't connect` | Start MySQL in XAMPP (port 3306) |
| `Access denied` | Set `LMS_DB_PASS`, then run `START.bat` again |
| "Nothing changed" message | Check the IDs, availability, loan limit or record status |

## Security and limitations
- Coursework only. Passwords use a single round of salted SHA-256, SSL is turned off and data is not encrypted.
- The app connects as MySQL `root`, and permissions are enforced by the app, not the database.
- The sign-up form lets a person request any role, so check the **Level** column before approving.
- `lms_backup.sql` contains password hashes. Keep it private.
- All sample data is for demonstration.

## License
[MIT](LICENSE) Code Solely Created by Crystelle Villanueva
