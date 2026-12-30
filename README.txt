1. Start Apache and MySQL in XAMPP. Open http://localhost/phpmyadmin, click Import,
   choose lms_db.sql, then Go. (Importing again RESETS lms_db.)
2. Close any running LMS window, then double-click START.bat (needs MSYS2 in C:\msys64).
Logins: admin/admin123, librarian/lib123, assistant/assist123, member/member123
New sign-ups wait for approval: admin > Users > select the PENDING row > Approve.
Set the LMS_DB_PASS environment variable if MySQL root has a password.
