/**
 * @file PersistenceManager.cpp
 * @author TV1 (Vy)
 * @brief Implements application-wide binary persistence.
 */

#include "core/PersistenceManager.h"

#include <filesystem>
#include <system_error>

#include "core/ApplicationData.h"

namespace {

    namespace fs = std::filesystem;

    // Directory Constants
    constexpr char CURRENT_DIRECTORY[] = "current";
    constexpr char STAGING_DIRECTORY[] = "staging";
    constexpr char BACKUP_DIRECTORY[] = "backup";

    // Archive Constants
    constexpr int MAX_ARCHIVE_ATTEMPTS = 10000;

    // Dataset File Names
    struct FilePair {
        const char* record;
        const char* pool;
    };

    constexpr FilePair WALLET_FILES{
        "wallets.bin", "walletNames.bin"
    };

    constexpr FilePair SOURCE_FILES{
        "sources.bin", "sourceNames.bin"
    };

    constexpr FilePair CATEGORY_FILES{
        "categories.bin", "categoryNames.bin"
    };

    constexpr FilePair TRANSACTION_FILES{
        "transactions.bin", "transactionDescriptions.bin"
    };

    constexpr FilePair RECURRING_FILES{
        "recurring.bin", "recurringDescriptions.bin"
    };

    constexpr FilePair DATASET_FILES[] = {
        WALLET_FILES,
        SOURCE_FILES,
        CATEGORY_FILES,
        TRANSACTION_FILES,
        RECURRING_FILES
    };

    // Filesystem Helpers
    bool isPathMissing(const fs::path& path) {
        std::error_code error;
        const fs::file_status status = fs::symlink_status(path, error);

        return status.type() == fs::file_type::not_found &&
               (!error || error == std::errc::no_such_file_or_directory);
    }

    bool hasCompleteDataset(const fs::path& directory) {
        std::error_code error;

        if (!fs::is_directory(fs::symlink_status(directory, error)) || error) {
            return false;
        }

        for (const FilePair& files : DATASET_FILES) {
            if (!fs::is_regular_file(fs::symlink_status(directory / files.record, error)) || error) {
                return false;
            }

            if (!fs::is_regular_file(fs::symlink_status(directory / files.pool, error)) || error) {
                return false;
            }
        }

        return true;
    }

    bool hasLegacyFiles(const fs::path& directory) {
        for (const FilePair& files : DATASET_FILES) {
            if (!isPathMissing(directory / files.record) || !isPathMissing(directory / files.pool)) {
                return true;
            }
        }

        return false;
    }

    bool loadDataset(ApplicationData& data, const fs::path& directory) {
        return data.walletManager.loadFromBinary((directory / WALLET_FILES.record).string(),
                                                 (directory / WALLET_FILES.pool).string())
            && data.incomeSourceManager.loadFromBinary((directory / SOURCE_FILES.record).string(),
                                                       (directory / SOURCE_FILES.pool).string())
            && data.expenseCategoryManager.loadFromBinary((directory / CATEGORY_FILES.record).string(),
                                                          (directory / CATEGORY_FILES.pool).string())
            && data.transactionManager.loadFromBinary((directory / TRANSACTION_FILES.record).string(),
                                                      (directory / TRANSACTION_FILES.pool).string())
            && data.recurringTransactionManager.loadFromBinary((directory / RECURRING_FILES.record).string(),
                                                               (directory / RECURRING_FILES.pool).string());
    }

    bool saveDataset(const ApplicationData& data, const fs::path& directory) {
        return data.walletManager.saveToBinary((directory / WALLET_FILES.record).string(),
                                               (directory / WALLET_FILES.pool).string())
            && data.incomeSourceManager.saveToBinary((directory / SOURCE_FILES.record).string(),
                                                     (directory / SOURCE_FILES.pool).string())
            && data.expenseCategoryManager.saveToBinary((directory / CATEGORY_FILES.record).string(),
                                                        (directory / CATEGORY_FILES.pool).string())
            && data.transactionManager.saveToBinary((directory / TRANSACTION_FILES.record).string(),
                                                    (directory / TRANSACTION_FILES.pool).string())
            && data.recurringTransactionManager.saveToBinary((directory / RECURRING_FILES.record).string(),
                                                             (directory / RECURRING_FILES.pool).string());
    }

    void removeDirectoryBestEffort(const fs::path& directory) noexcept {
        try {
            std::error_code error;
            fs::remove_all(directory, error);
        } catch (...) {
            // Preserve the remaining files if cleanup fails.
        }
    }

    bool archiveSnapshot(const fs::path& directory) {
        if (isPathMissing(directory)) {
            return true;
        }

        std::error_code error;

        if (!fs::is_directory(fs::symlink_status(directory, error)) ||
            error) {
            return false;
        }

        for (int suffix = 0; suffix < MAX_ARCHIVE_ATTEMPTS; suffix++) {
            fs::path archived = directory;
            archived += ".abandoned";

            if (suffix > 0) {
                archived += "." + std::to_string(suffix);
            }

            const fs::file_status status = fs::symlink_status(archived, error);

            if (status.type() == fs::file_type::not_found && (!error || error == std::errc::no_such_file_or_directory)) {
                fs::rename(directory, archived, error);

                return !error;
            }

            if (error) {
                return false;
            }
        }

        return false;
    }

    bool recoverBackup(ApplicationData& data, const fs::path& root) {
        const fs::path current = root / CURRENT_DIRECTORY;
        const fs::path staging = root / STAGING_DIRECTORY;
        const fs::path backup = root / BACKUP_DIRECTORY;

        std::error_code error;

        if (!fs::is_directory(fs::symlink_status(root, error)) || error) {
            return false;
        }

        // Recover only when current is missing.
        if (!isPathMissing(current) || !hasCompleteDataset(backup) || hasLegacyFiles(root)) {
            return false;
        }

        // Validate backup before modifying any files.
        if (!loadDataset(data, backup)) {
            return false;
        }

        // Preserve any unfinished staging snapshot.
        if (!archiveSnapshot(staging)) {
            return false;
        }

        // Restore the last committed snapshot.
        fs::rename(backup, current, error);

        return !error;
    }

    bool publishSnapshot(const fs::path& current, const fs::path& staging, const fs::path& backup, bool hasCurrent) {
        std::error_code error;

        if (hasCurrent) {
            fs::rename(current, backup, error);

            if (error) {
                return false;
            }
        }

        fs::rename(staging, current, error);

        if (error) {
            if (hasCurrent) {
                std::error_code rollbackError;
                fs::rename(backup, current, rollbackError);
            }

            return false;
        }

        if (hasCurrent) {
            removeDirectoryBestEffort(backup);
        }

        return true;
    }

} // namespace

// Constructors
PersistenceManager::PersistenceManager(const std::string& dataDirectory)
    : m_dataDirectory(dataDirectory) {}

// Persistence Operations
LoadResult PersistenceManager::loadAll(ApplicationData*& data) const {
    ApplicationData* candidate = nullptr;

    try {
        LoadResult result = inspectDataset();

        if (result == LoadResult::FIRST_RUN) {
            return result;
        }

        candidate = new ApplicationData();

        const fs::path root(m_dataDirectory);

        if (result == LoadResult::SUCCESS) {
            if (!loadDataset(*candidate, root / CURRENT_DIRECTORY) || !archiveSnapshot(root / STAGING_DIRECTORY) || !archiveSnapshot(root / BACKUP_DIRECTORY)) {
                delete candidate;
                return LoadResult::FAILED;
            }
        } else {
            if (!recoverBackup(*candidate, root)) {
                delete candidate;
                return LoadResult::FAILED;
            }
        }

    } catch (...) {
        delete candidate;
        return LoadResult::FAILED;
    }

    delete data;
    data = candidate;

    return LoadResult::SUCCESS;
}

bool PersistenceManager::saveAll(const ApplicationData& data) const {
    try {
        LoadResult result = inspectDataset();

        if (result == LoadResult::FAILED) {
            return false;
        }

        // Validate the existing snapshot before replacing it.
        if (result == LoadResult::SUCCESS) {
            ApplicationData existingData;

            const fs::path current = fs::path(m_dataDirectory) / CURRENT_DIRECTORY;

            if (!loadDataset(existingData, current)) {
                return false;
            }
        }

        const fs::path root(m_dataDirectory);
        const fs::path current = root / CURRENT_DIRECTORY;
        const fs::path staging = root / STAGING_DIRECTORY;
        const fs::path backup = root / BACKUP_DIRECTORY;

        std::error_code error;

        fs::create_directories(root, error);

        if (error) {
            return false;
        }

        if (!isPathMissing(staging) || !isPathMissing(backup)) {
            return false;
        }

        if (!fs::create_directory(staging, error) || error) {
            return false;
        }

        try {
            if (saveDataset(data, staging) && hasCompleteDataset(staging) &&
                publishSnapshot(current, staging, backup, result == LoadResult::SUCCESS)) {

                return true;
            }
        } catch (...) {
            // Discard the incomplete staging dataset.
        }

        removeDirectoryBestEffort(staging);
        return false;

    } catch (...) {
        return false;
    }
}

// Private Helpers
LoadResult PersistenceManager::inspectDataset() const {
    if (m_dataDirectory.empty()) {
        return LoadResult::FAILED;
    }

    const fs::path root(m_dataDirectory);

    if (isPathMissing(root)) {
        return LoadResult::FIRST_RUN;
    }

    std::error_code error;

    if (!fs::is_directory(fs::symlink_status(root, error)) || error) {
        return LoadResult::FAILED;
    }

    if (!isPathMissing(root / CURRENT_DIRECTORY)) {
        return hasCompleteDataset(root / CURRENT_DIRECTORY) ?
               LoadResult::SUCCESS : LoadResult::FAILED;
    }

    if (!isPathMissing(root / BACKUP_DIRECTORY) ||
        !isPathMissing(root / STAGING_DIRECTORY) ||
        hasLegacyFiles(root)) {
        return LoadResult::FAILED;
    }

    return LoadResult::FIRST_RUN;
}
