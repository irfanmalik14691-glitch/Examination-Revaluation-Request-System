
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <stdexcept>
#include <vector>
#include <limits>
using namespace std;

// Custom Exception Class
class RevalException : public exception {
    string message;

public:
    RevalException(string msg) {
        message = msg;
    }

    const char* what() const noexcept override {
        return message.c_str();
    }
};

// Request Class
class Request {
public:
    string requestID;
    string rollNo;
    string subject;
    int oldMarks;
    int newMarks;
    int requestDate;
    int deadline;
    bool alreadyRevalued;

    Request() {
        oldMarks = 0;
        newMarks = 0;
        requestDate = 0;
        deadline = 0;
        alreadyRevalued = false;
    }

    void display() const {
        cout << left << setw(12) << requestID
             << setw(12) << rollNo
             << setw(18) << subject
             << setw(10) << oldMarks
             << setw(10) << newMarks << endl;
    }
};

// Revaluation Desk Class
class RevaluationDesk {
private:
    static int processedCount;

    int accepted;
    int rejected;
    int marksChanged;
    int lateRequests;
    int duplicateRequests;

    vector<string> processedIDs;
    vector<string> revaluedPapers;

    string paperKey(string roll, string subject) {
        return roll + "|" + subject;
    }

    bool contains(const vector<string>& data, const string& value) {
        for (const string& item : data) {
            if (item == value)
                return true;
        }
        return false;
    }

    void loadPreviousResults() {
        ifstream file("results.txt");
        string line;

        while (getline(file, line)) {
            stringstream ss(line);
            string id, roll, subject, oldM, newM, status, reason;

            getline(ss, id, '|');
            getline(ss, roll, '|');
            getline(ss, subject, '|');
            getline(ss, oldM, '|');
            getline(ss, newM, '|');
            getline(ss, status, '|');
            getline(ss, reason, '|');

            if (!id.empty())
                processedIDs.push_back(id);

            if (status == "ACCEPTED")
                revaluedPapers.push_back(paperKey(roll, subject));
        }
        file.close();
    }

    void validateRequest(const Request& r) {
        if (r.requestDate > r.deadline)
            throw RevalException("Request submitted after deadline!");

        if (r.alreadyRevalued ||
            contains(revaluedPapers, paperKey(r.rollNo, r.subject)))
            throw RevalException("Paper has already been revaluated!");

        if (r.oldMarks < 0 || r.oldMarks > 100 ||
            r.newMarks < 0 || r.newMarks > 100)
            throw RevalException("Invalid marks entered!");

        if (r.requestID.empty() || r.rollNo.empty() || r.subject.empty())
            throw RevalException("Incomplete request details!");
    }

public:
    RevaluationDesk() {
        accepted = rejected = marksChanged = 0;
        lateRequests = duplicateRequests = 0;
        loadPreviousResults();
    }

    static int getProcessedCount() {
        return processedCount;
    }

    void addRequest() {
        Request r;

        cout << "\nEnter Request ID: ";
        cin >> r.requestID;

        cout << "Enter Student Roll Number: ";
        cin >> r.rollNo;

        cout << "Enter Subject Name (no spaces): ";
        cin >> r.subject;

        cout << "Enter Old Marks: ";
        cin >> r.oldMarks;

        cout << "Enter New Marks after revaluation: ";
        cin >> r.newMarks;

        cout << "Enter Request Date (YYYYMMDD): ";
        cin >> r.requestDate;

        cout << "Enter Deadline (YYYYMMDD): ";
        cin >> r.deadline;

        char choice;
        cout << "Was this paper already revaluated? (Y/N): ";
        cin >> choice;

        r.alreadyRevalued = (choice == 'Y' || choice == 'y');

        ofstream file("requests.txt", ios::app);

        if (!file) {
            cout << "Error opening requests.txt!\n";
            return;
        }

        file << r.requestID << "|"
             << r.rollNo << "|"
             << r.subject << "|"
             << r.oldMarks << "|"
             << r.newMarks << "|"
             << r.requestDate << "|"
             << r.deadline << "|"
             << (r.alreadyRevalued ? "Y" : "N")
             << "\n";

        file.close();

        cout << "\nRequest added successfully!\n";
    }

    void processRequests() {
        Request requests[100];
        int count = 0;

        ifstream file("requests.txt");

        if (!file) {
            cout << "\nrequests.txt not found!\n";
            return;
        }

        string line;

        while (getline(file, line) && count < 100) {
            if (line.empty())
                continue;

            stringstream ss(line);
            string oldM, newM, date, deadline, reval;

            Request r;

            getline(ss, r.requestID, '|');
            getline(ss, r.rollNo, '|');
            getline(ss, r.subject, '|');
            getline(ss, oldM, '|');
            getline(ss, newM, '|');
            getline(ss, date, '|');
            getline(ss, deadline, '|');
            getline(ss, reval, '|');

            try {
                if (r.requestID.empty() || r.rollNo.empty() ||
                    r.subject.empty() || oldM.empty() ||
                    newM.empty() || date.empty() ||
                    deadline.empty() || reval.empty())
                    throw RevalException("Malformed request record!");

                size_t pos;
                r.oldMarks = stoi(oldM, &pos);
                if (pos != oldM.size())
                    throw RevalException("Invalid old marks!");

                r.newMarks = stoi(newM, &pos);
                if (pos != newM.size())
                    throw RevalException("Invalid new marks!");

                r.requestDate = stoi(date, &pos);
                if (pos != date.size())
                    throw RevalException("Invalid request date!");

                r.deadline = stoi(deadline, &pos);
                if (pos != deadline.size())
                    throw RevalException("Invalid deadline!");

                if (reval != "Y" && reval != "N")
                    throw RevalException("Invalid revaluation flag!");

                r.alreadyRevalued = (reval == "Y");
            }
            catch (const RevalException& e) {
                cout << "Invalid record: " << e.what() << endl;
                continue;
            }
            catch (...) {
                cout << "Invalid numeric data in request file.\n";
                continue;
            }

            requests[count++] = r;
        }

        file.close();

        ofstream output("results.txt", ios::app);

        if (!output) {
            cout << "Unable to open results.txt!\n";
            return;
        }

        for (int i = 0; i < count; i++) {
            Request r = requests[i];

            if (contains(processedIDs, r.requestID)) {
                cout << "\nRequest " << r.requestID
                     << " already processed. Skipping.\n";
                continue;
            }

            processedCount++;

            try {
                validateRequest(r);

                output << r.requestID << "|"
                       << r.rollNo << "|"
                       << r.subject << "|"
                       << r.oldMarks << "|"
                       << r.newMarks << "|"
                       << "ACCEPTED|"
                       << "Request approved\n";

                accepted++;

                if (r.oldMarks != r.newMarks)
                    marksChanged++;

                revaluedPapers.push_back(paperKey(r.rollNo, r.subject));
                cout << "\n" << r.requestID << ": ACCEPTED\n";
            }
            catch (const RevalException& e) {
                output << r.requestID << "|"
                       << r.rollNo << "|"
                       << r.subject << "|"
                       << r.oldMarks << "|"
                       << r.newMarks << "|"
                       << "REJECTED|"
                       << e.what() << "\n";

                rejected++;

                string reason = e.what();

                if (reason.find("deadline") != string::npos)
                    lateRequests++;

                if (reason.find("already been revaluated") != string::npos)
                    duplicateRequests++;

                cout << "\n" << r.requestID
                     << ": REJECTED - " << e.what() << endl;
            }

            processedIDs.push_back(r.requestID);
        }

        output.close();

        cout << "\nAll new requests processed!\n";
    }

    void showSummary() {
        cout << "\n";
        cout << "========================================\n";
        cout << "       REVALUATION SUMMARY REPORT\n";
        cout << "========================================\n";

        cout << "Requests Processed : " << processedCount << endl;
        cout << "Accepted Requests  : " << accepted << endl;
        cout << "Rejected Requests  : " << rejected << endl;
        cout << "Late Requests      : " << lateRequests << endl;
        cout << "Duplicate Requests : " << duplicateRequests << endl;
        cout << "Marks Changed Cases: " << marksChanged << endl;

        cout << "========================================\n";
    }

    void viewResults() {
        ifstream file("results.txt");

        if (!file) {
            cout << "\nNo results available yet.\n";
            return;
        }

        string line;

        cout << "\n========== REVALUATION RESULTS ==========\n";

        while (getline(file, line)) {
            stringstream ss(line);
            string id, roll, subject, oldM, newM, status, reason;

            getline(ss, id, '|');
            getline(ss, roll, '|');
            getline(ss, subject, '|');
            getline(ss, oldM, '|');
            getline(ss, newM, '|');
            getline(ss, status, '|');
            getline(ss, reason, '|');

            cout << "\nRequest ID : " << id;
            cout << "\nRoll No    : " << roll;
            cout << "\nSubject    : " << subject;
            cout << "\nOld Marks  : " << oldM;
            cout << "\nNew Marks  : " << newM;
            cout << "\nStatus     : " << status;
            cout << "\nReason     : " << reason << endl;
        }

        file.close();
    }
};

// Static member definition
int RevaluationDesk::processedCount = 0;

// Main Function
int main() {
    RevaluationDesk desk;
    int choice;

    do {
        cout << "\n";
        cout << "========================================\n";
        cout << "   EXAMINATION REVALUATION TRACKER\n";
        cout << "========================================\n";
        cout << "1. Add New Revaluation Request\n";
        cout << "2. Process All Requests\n";
        cout << "3. View Revaluation Results\n";
        cout << "4. Display Summary Report\n";
        cout << "5. Exit\n";
        cout << "========================================\n";
        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a valid number!\n";
            continue;
        }

        switch (choice) {
            case 1:
                desk.addRequest();
                break;

            case 2:
                desk.processRequests();
                break;

            case 3:
                desk.viewResults();
                break;

            case 4:
                desk.showSummary();
                break;

            case 5:
                cout << "\nThank you for using the system!\n";
                break;

            default:
                cout << "\nInvalid choice! Try again.\n";
        }

    } while (choice != 5);

    return 0;
}
