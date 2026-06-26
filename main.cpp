#include <iostream>
#include <fstream>
#include <map>
#include <string>
#include <sstream>
#include <vector>

class KeyValueEngine {
private:
    std::map<std::string, std::string> memtable;
    std::string wal_filename;
    std::ofstream wal_file;
    size_t write_count;
    const size_t FLUSH_THRESHOLD = 5; // flush to storage after 5 writes

    // flushes memory table to a permanent ledger file
    void flush_to_sstable() {
        std::cout << "[engine] memtable hit threshold. flushing to sstable.db...\n";
        std::ofstream sstable("sstable.db", std::ios::app);
        
        for (const auto& pair : memtable) {
            sstable << pair.first << ":" << pair.second << "\n";
        }
        
        sstable.close();
        
        // clear wal log since data is now safely stored permanently
        wal_file.close();
        std::ofstream clear_wal(wal_filename, std::ios::trunc);
        clear_wal.close();
        
        // reopen wal in append mode for future operations
        wal_file.open(wal_filename, std::ios::app);
        write_count = 0;
    }

public:
    KeyValueEngine(std::string log_path) : wal_filename(log_path), write_count(0) {
        // trigger recovery sequence to rebuild state before accepting new entries
        recover_from_wal();
        wal_file.open(wal_filename, std::ios::app);
    }

    ~KeyValueEngine() {
        if (wal_file.is_open()) {
            wal_file.close();
        }
    }

    // write ahead logging system handles persistence before memory insertion
    void put(const std::string& key, const std::string& value) {
        if (wal_file.is_open()) {
            wal_file << key << "," << value << "\n";
            wal_file.flush(); // force immediate OS synchronization to disk
        }

        memtable[key] = value;
        write_count++;

        if (write_count >= FLUSH_THRESHOLD) {
            flush_to_sstable();
        }
    }

    std::string get(const std::string& key) {
        if (memtable.find(key) != memtable.end()) {
            return memtable[key];
        }
        return "NOT_FOUND";
    }

    // parses chronological logs sequentially to handle unexpected crashes
    void recover_from_wal() {
        std::ifstream lookup_file(wal_filename);
        if (!lookup_file.is_open()) {
            return; // no log file found, starting fresh database instance
        }

        std::cout << "[engine] active log detected. executing recovery sequence...\n";
        std::string line;
        size_t recovered_records = 0;

        while (std::getline(lookup_file, line)) {
            std::stringstream ss(line);
            std::string key, value;
            if (std::getline(ss, key, ',') && std::getline(ss, value)) {
                memtable[key] = value;
                recovered_records++;
            }
        }
        lookup_file.close();
        std::cout << "[engine] recovery complete. restored " << recovered_records << " keys into memory\n";
    }
};

int main() {
    std::cout << "initializing database engine internals...\n";
    
    // instance 1: simulate writing data and crashing unexpectedly
    {
        KeyValueEngine db("wal.log");
        db.put("user_101", "shivam");
        db.put("user_102", "prakhar");
        db.put("role_101", "systems_engineer");
        
        std::cout << "current memory state for user_101: " << db.get("user_101") << "\n";
        std::cout << "[simulated crash] terminating process abruptly without graceful closes...\n\n";
    }

    // instance 2: boot engine again, it reads disk files and rebuilds state automatically
    std::cout << "rebooting database engine instance...\n";
    KeyValueEngine recovered_db("wal.log");
    
    std::cout << "verifying recovered state for user_102: " << recovered_db.get("user_102") << "\n";
    std::cout << "verifying recovered state for role_101: " << recovered_db.get("role_101") << "\n";

    return 0;
}