/*Payroll System - CO1409 Assignment 2 (For Grade Bands 80 – 100)
Student Name: [J.G.Maleesha Dewshan]
Student ID:   [G21337806]*/

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cctype>
#include <set>

using namespace std;

// Constants
const double TAX_RATE = 0.20;
const double TAX_ALLOWANCE = 12570.0;  // Annual tax-free allowance in the UK (not monthly)
const string EMPLOYEE_FILE = "employees.txt";
const vector<string> DEFAULT_PAY_FILES = { "Jan25.txt", "Feb25.txt", "Mar25.txt", "Apr25.txt" };
const string ERROR_FILE = "errors.txt";

// Magic number replacements
const double MAX_HOURS_PER_MONTH = 400.0;
const double MAX_HOURLY_RATE = 500.0;
const int PAY_HEADER_WIDTH = 74;
const int TOTALS_HEADER_WIDTH = 70;
const int MENU_MIN_OPTION = 1;
const int MENU_MAX_OPTION = 9;
const int SORT_MIN_OPTION = 1;
const int SORT_MAX_OPTION = 3;
const int MENU_QUIT_OPTION = 9;
const int MONTHS_IN_YEAR = 12;
const int MENU_INPUT_LENGTH = 1;
const char DIGIT_ZERO_CHAR = '0';

// Utility Functions
string toUpper(const string& s)
{
    string result = s;
    transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c)
        {
            return toupper(c);
        });
    return result;
}

string toLower(const string& s)
{
    string result = s;
    transform(result.begin(), result.end(), result.begin(),
        [](unsigned char c)
        {
            return tolower(c);
        });
    return result;
}

string trim(const string& s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end = s.find_last_not_of(" \t\r\n");
    if (start == string::npos)
    {
        return "";
    }
    return s.substr(start, end - start + 1);
}

bool isValidMenuInput(const string& input, int& choice)
{
    string trimmed = trim(input);

    // Check for "quit" command (case insensitive)
    if (toLower(trimmed) == "quit")
    {
        choice = MENU_QUIT_OPTION; // Map quit to menu option 9
        return true;
    }

    // Check if input is a single digit
    if (trimmed.length() != MENU_INPUT_LENGTH || !isdigit(trimmed[0]))
    {
        return false;
    }

    // Convert to integer
    choice = trimmed[0] - DIGIT_ZERO_CHAR;

    // Check if it's a valid menu option
    return (choice >= MENU_MIN_OPTION && choice <= MENU_MAX_OPTION);
}

// Error Logger (Singleton for global error recording)
class ErrorLogger
{
    vector<pair<string, string>> errors; // pair: filename, description

public:
    void log(const string& file, const string& description)
    {
        errors.emplace_back(file, description);
    }

    void writeToFile(const string& filename = ERROR_FILE)
    {
        if (errors.empty())
        {
            return;
        }
        ofstream fout(filename, ios::out);
        if (!fout)
        {
            cerr << "Unable to write errors to " << filename << "\n";
            return;
        }
        fout << "Name of pay file\tError description\n";
        cout << "Name of pay file\tError description\n";
        for (const auto& entry : errors)
        {
            fout << entry.first << "\t\t" << entry.second << "\n";
            cout << entry.first << "\t\t" << entry.second << "\n";
        }
        fout.close();
    }
};

// Global error logger instance
ErrorLogger g_errorLogger;

// Employee class
class Employee
{
    string id;
    string name;
    double hourlyRate;

public:
    Employee()
        : id(""), name(""), hourlyRate(0.0)
    {
    }

    Employee(const string& id_, const string& name_, double rate_)
        : id(id_), name(name_), hourlyRate(rate_)
    {
    }

    string getID() const
    {
        return id;
    }

    string getName() const
    {
        return name;
    }

    double getRate() const
    {
        return hourlyRate;
    }

    void setID(const string& id_)
    {
        id = id_;
    }

    void setName(const string& n)
    {
        name = n;
    }

    void setRate(double r)
    {
        hourlyRate = r;
    }

    void display() const
    {
        cout << "ID: " << id << ", Name: " << name
            << ", Hourly Rate: £" << fixed << setprecision(2) << hourlyRate << '\n';
    }
};

// PayRecord class
class PayRecord
{
public:
    string empID;
    double hoursWorked;
    double grossPay;
    double taxDeducted;
    double netPay;
    bool valid;

    PayRecord(const string& id, double hours, double rate)
        : empID(id), hoursWorked(hours), grossPay(0.0), taxDeducted(0.0), netPay(0.0), valid(true)
    {
        compute(rate);
    }

    PayRecord()
        : empID(""), hoursWorked(0.0), grossPay(0.0), taxDeducted(0.0), netPay(0.0), valid(false)
    {
    }

    void compute(double rate)
    {
        grossPay = hoursWorked * rate;
        // Calculate annual income and tax
        double annualIncome = grossPay * MONTHS_IN_YEAR;
        double taxable = annualIncome - TAX_ALLOWANCE;
        taxDeducted = 0.0;
        if (taxable > 0.0)
        {
            taxDeducted = (taxable * TAX_RATE) / MONTHS_IN_YEAR; // monthly tax
        }
        netPay = grossPay - taxDeducted;
        if (netPay < 0.0)
        {
            netPay = 0.0; // Prevent negative pay
        }
    }
};

// PayrollSystem class
class PayrollSystem
{
    map<string, Employee> employees;
    map<string, map<string, PayRecord>> payData;
    set<string> loadedPayFiles;

    struct EmployeeTotals
    {
        double totalHours = 0.0;
        double totalGross = 0.0;
        double totalNet = 0.0;
    };

    map<string, EmployeeTotals> employeeTotals;

    void printPayHeader() const
    {
        cout << left
            << setw(8) << "EmpID"
            << setw(12) << "Name"
            << setw(10) << "Rate"
            << setw(10) << "Hours"
            << setw(12) << "GrossPay"
            << setw(12) << "Tax"
            << setw(12) << "NetPay" << "\n";
        cout << string(PAY_HEADER_WIDTH, '-') << "\n";
    }

    void printPayRecord(const Employee& e, const PayRecord& p) const
    {
        cout << left
            << setw(8) << e.getID()
            << setw(12) << e.getName()
            << "£" << setw(9) << fixed << setprecision(2) << e.getRate()
            << setw(10) << fixed << setprecision(2) << p.hoursWorked
            << "£" << setw(11) << fixed << setprecision(2) << p.grossPay
            << "£" << setw(11) << fixed << setprecision(2) << p.taxDeducted
            << "£" << setw(11) << fixed << setprecision(2) << p.netPay << "\n";
    }

    bool isValidHours(double hours) const
    {
        return (hours >= 0.0 && hours <= MAX_HOURS_PER_MONTH);
    }

    bool isValidRate(double rate) const
    {
        return (rate >= 0.0 && rate <= MAX_HOURLY_RATE);
    }

    string getMonthKey(const string& filename) const
    {
        string base = filename;
        if (base.size() > 4 && base.substr(base.size() - 4) == ".txt")
        {
            base = base.substr(0, base.size() - 4);
        }
        return base;
    }

    void outputMonthToFile(const string& month, const string& fname)
    {
        ofstream fout(fname);
        if (!fout)
        {
            cerr << "Error: Cannot write to " << fname << "\n";
            return;
        }
        fout << "EmpID\tGrossPay\tTax\t\tNetPay\n";
        if (payData.find(month) == payData.end())
        {
            fout << "(No data)\n";
            return;
        }
        for (const auto& pr : payData[month])
        {
            auto empIt = employees.find(pr.first);
            if (empIt != employees.end() && pr.second.valid)
            {
                fout << pr.first << "\t"
                    << fixed << setprecision(2) << pr.second.grossPay << "\t\t"
                    << fixed << setprecision(2) << pr.second.taxDeducted << "\t\t"
                    << fixed << setprecision(2) << pr.second.netPay << "\n";
            }
        }
        fout.close();
    }

    void computeEmployeeTotals()
    {
        employeeTotals.clear();
        for (const auto& m : payData)
        {
            for (const auto& pr : m.second)
            {
                if (pr.second.valid)
                {
                    employeeTotals[pr.first].totalHours += pr.second.hoursWorked;
                    employeeTotals[pr.first].totalGross += pr.second.grossPay;
                    employeeTotals[pr.first].totalNet += pr.second.netPay;
                }
            }
        }
    }

    bool checkPayFileIntegrity(const string& filename)
    {
        ifstream fin(filename);
        if (!fin)
        {
            return false;
        }
        string line;
        int lineNum = 1;
        while (getline(fin, line))
        {
            istringstream iss(line);
            string empID;
            double hours;
            if (!(iss >> empID))
            {
                ++lineNum;
                continue;
            }
            string empIDUpper = toUpper(trim(empID));
            if (employees.find(empIDUpper) == employees.end())
            {
                ostringstream msg;
                msg << empID << " is not a valid employee ID number.";
                g_errorLogger.log(filename, msg.str());
            }
            if (iss >> hours)
            {
                if (!isValidHours(hours))
                {
                    ostringstream msg;
                    msg << "Invalid hours (" << hours << ") for employee " << empID << " on line " << lineNum;
                    g_errorLogger.log(filename, msg.str());
                }
            }
            ++lineNum;
        }
        fin.close();
        return true;
    }

public:
    PayrollSystem()
    {
    }

    bool loadEmployees(const string& filename = EMPLOYEE_FILE)
    {
        ifstream fin(filename);
        if (!fin)
        {
            cerr << "Error: Cannot open employee file " << filename << "\n";
            return false;
        }
        employees.clear();
        string line;
        int lineNum = 1;
        while (getline(fin, line))
        {
            istringstream iss(line);
            string id, name;
            double rate;
            if (!(iss >> id >> name >> rate))
            {
                ostringstream msg;
                msg << "Employee record on line " << lineNum << " incomplete or invalid.";
                g_errorLogger.log(filename, msg.str());
                ++lineNum;
                continue;
            }
            if (!isValidRate(rate))
            {
                ostringstream msg;
                msg << "Invalid rate (" << rate << ") for " << id << " on line " << lineNum;
                g_errorLogger.log(filename, msg.str());
                ++lineNum;
                continue;
            }
            string idUpper = toUpper(id);
            employees[idUpper] = Employee(id, name, rate);
            ++lineNum;
        }
        fin.close();
        return !employees.empty();
    }

    string loadPayFile(const string& filename)
    {
        ifstream fin(filename);
        if (!fin)
        {
            cerr << "Error: Cannot open pay file " << filename << "\n";
            g_errorLogger.log(filename, "File could not be opened or does not exist.");
            return "";
        }
        string month = getMonthKey(filename);

        string line;
        int lineNum = 1;
        int validRecords = 0, errorRecords = 0;
        payData[month].clear();

        while (getline(fin, line))
        {
            line = trim(line);
            if (line.empty())
            {
                ++lineNum;
                continue;
            }
            istringstream iss(line);
            string empID;
            double hours;
            if (!(iss >> empID))
            {
                ostringstream msg;
                msg << "Pay entry on line " << lineNum << " is incomplete.";
                g_errorLogger.log(filename, msg.str());
                ++errorRecords;
                ++lineNum;
                continue;
            }
            if (!(iss >> hours))
            {
                ostringstream msg;
                msg << "Pay entry for " << empID << " is incomplete.";
                g_errorLogger.log(filename, msg.str());
                ++errorRecords;
                ++lineNum;
                continue;
            }
            string empIDUpper = toUpper(trim(empID));
            auto empIt = employees.find(empIDUpper);
            if (empIt == employees.end())
            {
                ostringstream msg;
                msg << empID << " is not a valid employee ID number.";
                g_errorLogger.log(filename, msg.str());
                ++errorRecords;
                ++lineNum;
                continue;
            }
            if (!isValidHours(hours))
            {
                ostringstream msg;
                msg << "Invalid hours (" << hours << ") for employee " << empID << " on line " << lineNum;
                g_errorLogger.log(filename, msg.str());
                ++errorRecords;
                ++lineNum;
                continue;
            }
            PayRecord pr(empIDUpper, hours, empIt->second.getRate());
            payData[month][empIDUpper] = pr;
            ++validRecords;
            ++lineNum;
        }
        fin.close();

        loadedPayFiles.insert(filename);
        outputMonthToFile(month, month + "_output.txt");
        computeEmployeeTotals();
        cout << validRecords << " records loaded from " << filename
            << ", " << errorRecords << " error(s).\n";
        return month;
    }

    void loadPayFilesInteractive()
    {
        cout << "\n== Load Pay Files ==\n";
        cout << "Enter pay file name (e.g., Jan25.txt), or 'quit' to finish:\n";
        string fname;
        while (true)
        {
            cout << "File: ";
            getline(cin, fname);
            fname = trim(fname);
            if (toLower(fname) == "quit")
            {
                break;
            }
            if (fname.empty())
            {
                continue;
            }
            loadPayFile(fname);
        }
        computeEmployeeTotals();
    }

    void displayPayForMonth(const string& month) const
    {
        auto it = payData.find(month);
        if (it == payData.end() || it->second.empty())
        {
            cout << "No pay data for " << month << ".\n";
            return;
        }
        printPayHeader();
        for (const auto& pr : it->second)
        {
            auto empIt = employees.find(pr.first);
            if (empIt != employees.end() && pr.second.valid)
            {
                printPayRecord(empIt->second, pr.second);
            }
        }
        cout << '\n';
    }

    void displayAllPayRecords() const
    {
        cout << "\n== All Pay Records ==\n";
        for (const auto& m : payData)
        {
            cout << "--- " << m.first << " ---\n";
            displayPayForMonth(m.first);
        }
    }

    void displayEmployeePay(const string& empID) const
    {
        string empIDUpper = toUpper(empID);
        auto empIt = employees.find(empIDUpper);
        if (empIt == employees.end())
        {
            cout << "Employee ID not found.\n";
            return;
        }
        cout << "Pay records for " << empIt->second.getName() << " (" << empIDUpper << "):\n";
        printPayHeader();
        bool found = false;
        for (const auto& m : payData)
        {
            auto prIt = m.second.find(empIDUpper);
            if (prIt != m.second.end() && prIt->second.valid)
            {
                printPayRecord(empIt->second, prIt->second);
                found = true;
            }
        }
        if (!found)
        {
            cout << "No pay records found.\n";
        }
    }

    void displayTotalsAllEmployees() const
    {
        cout << "\n== Total Pay for All Employees ==\n";
        cout << left
            << setw(8) << "EmpID"
            << setw(12) << "Name"
            << setw(10) << "Rate"
            << setw(12) << "TotHours"
            << setw(14) << "TotGross"
            << setw(14) << "TotNet" << "\n";
        cout << string(TOTALS_HEADER_WIDTH, '-') << "\n";

        for (const auto& emp : employees)
        {
            const string& id = emp.first;
            const Employee& e = emp.second;
            auto it = employeeTotals.find(id);
            double hours = 0.0, gross = 0.0, net = 0.0;
            if (it != employeeTotals.end())
            {
                hours = it->second.totalHours;
                gross = it->second.totalGross;
                net = it->second.totalNet;
            }
            cout << left
                << setw(8) << id
                << setw(12) << e.getName()
                << "£" << setw(9) << fixed << setprecision(2) << e.getRate()
                << setw(12) << fixed << setprecision(2) << hours
                << "£" << setw(13) << fixed << setprecision(2) << gross
                << "£" << setw(13) << fixed << setprecision(2) << net << "\n";
        }
        cout << '\n';
    }

    void sortAndDisplayEmployees(int criteria) const
    {
        struct SortItem
        {
            string id;
            string name;
            double hourlyRate;
            double totHours;
            double totGross;
            double totNet;
        };

        vector<SortItem> items;
        for (const auto& emp : employees)
        {
            auto it = employeeTotals.find(emp.first);
            double hours = 0.0, gross = 0.0, net = 0.0;
            if (it != employeeTotals.end())
            {
                hours = it->second.totalHours;
                gross = it->second.totalGross;
                net = it->second.totalNet;
            }
            items.push_back({ emp.first, emp.second.getName(), emp.second.getRate(), hours, gross, net });
        }
        switch (criteria)
        {
        case 1:
            sort(items.begin(), items.end(),
                [](const SortItem& a, const SortItem& b)
                {
                    return a.hourlyRate > b.hourlyRate;
                });
            cout << "Sorted by Hourly Rate (Descending):\n";
            break;
        case 2:
            sort(items.begin(), items.end(),
                [](const SortItem& a, const SortItem& b)
                {
                    return a.totHours > b.totHours;
                });
            cout << "Sorted by Total Hours Worked (Descending):\n";
            break;
        case 3:
            sort(items.begin(), items.end(),
                [](const SortItem& a, const SortItem& b)
                {
                    return a.totGross > b.totGross;
                });
            cout << "Sorted by Total Gross Pay (Descending):\n";
            break;
        default:
            cout << "Invalid sort criteria.\n";
            return;
        }
        cout << left
            << setw(8) << "EmpID"
            << setw(12) << "Name"
            << setw(10) << "Rate"
            << setw(12) << "TotHours"
            << setw(14) << "TotGross"
            << setw(14) << "TotNet" << "\n";
        cout << string(TOTALS_HEADER_WIDTH, '-') << "\n";
        for (const auto& it : items)
        {
            cout << left
                << setw(8) << it.id
                << setw(12) << it.name
                << "£" << setw(9) << fixed << setprecision(2) << it.hourlyRate
                << setw(12) << fixed << setprecision(2) << it.totHours
                << "£" << setw(13) << fixed << setprecision(2) << it.totGross
                << "£" << setw(13) << fixed << setprecision(2) << it.totNet << "\n";
        }
        cout << "\n";
    }

    void verifyAllPayFiles()
    {
        for (const auto& fname : loadedPayFiles)
        {
            cout << "Verifying " << fname << "... ";
            if (checkPayFileIntegrity(fname))
            {
                cout << "OK\n";
            }
            else
            {
                cout << "FAILED\n";
            }
        }
    }

    void saveErrorLog()
    {
        g_errorLogger.writeToFile();
        cout << "Errors (if any) written to " << ERROR_FILE << ".\n";
    }

    void runMenu()
    {
        while (true)
        {
            cout << "\n--- Payroll System Menu ---\n";
            cout << "1. Load pay files (interactive)\n";
            cout << "2. Display pay records for a month\n";
            cout << "3. Display all pay records\n";
            cout << "4. Display totals for each employee\n";
            cout << "5. Search for employee pay record\n";
            cout << "6. Sort employees\n";
            cout << "7. Verify all pay files\n";
            cout << "8. Save error log\n";
            cout << "9. Quit\n";
            cout << "Enter your choice (" << MENU_MIN_OPTION << "-" << MENU_MAX_OPTION << " or 'quit'): ";

            string input;
            getline(cin, input);

            int choice = 0;
            if (!isValidMenuInput(input, choice))
            {
                cout << "Invalid input. Please enter a number between " << MENU_MIN_OPTION << "-" << MENU_MAX_OPTION << " or 'quit'.\n";
                continue;
            }

            switch (choice)
            {
            case 1:
                loadPayFilesInteractive();
                break;
            case 2:
            {
                cout << "Enter month (e.g., Jan25, Feb25) or 'quit': ";
                string m;
                getline(cin, m);
                m = trim(m);
                if (toLower(m) == "quit")
                {
                    break;
                }
                displayPayForMonth(m);
                break;
            }
            case 3:
                displayAllPayRecords();
                break;
            case 4:
                displayTotalsAllEmployees();
                break;
            case 5:
            {
                cout << "Enter Employee ID or 'quit': ";
                string id;
                getline(cin, id);
                id = trim(id);
                if (toLower(id) == "quit")
                {
                    break;
                }
                displayEmployeePay(id);
                break;
            }
            case 6:
            {
                cout << "Sort by (" << SORT_MIN_OPTION << " = Hourly Rate, " << SORT_MIN_OPTION + 1 << " = Total Hours Worked, " << SORT_MIN_OPTION + 2 << " = Total Gross Pay) or 'quit': ";
                string sortInput;
                getline(cin, sortInput);
                if (toLower(trim(sortInput)) == "quit")
                {
                    break;
                }

                int crit = 0;
                if (sortInput.length() == 1 && isdigit(sortInput[0]))
                {
                    crit = sortInput[0] - '0';
                    if (crit >= SORT_MIN_OPTION && crit <= SORT_MAX_OPTION)
                    {
                        sortAndDisplayEmployees(crit);
                    }
                    else
                    {
                        cout << "Invalid sort option. Please enter " << SORT_MIN_OPTION << ", " << SORT_MIN_OPTION + 1 << ", or " << SORT_MIN_OPTION + 2 << ".\n";
                    }
                }
                else
                {
                    cout << "Invalid input. Please enter " << SORT_MIN_OPTION << ", " << SORT_MIN_OPTION + 1 << ", or " << SORT_MIN_OPTION + 2 << ".\n";
                }
                break;
            }
            case 7:
                verifyAllPayFiles();
                break;
            case 8:
                saveErrorLog();
                break;
            case MENU_QUIT_OPTION:
                cout << "Goodbye!\n";
                return;
            }
        }
    }

    void autoLoadDefaultPayFiles()
    {
        for (const auto& fname : DEFAULT_PAY_FILES)
        {
            loadPayFile(fname);
        }
        computeEmployeeTotals();
    }
};

int main()
{
    cout << "=== Payroll System ===\n";

    PayrollSystem payroll;
    if (!payroll.loadEmployees())
    {
        cerr << "Cannot proceed without employees file.\n";
        return 1;
    }

    payroll.runMenu();
    payroll.saveErrorLog();
    return 0;
}
