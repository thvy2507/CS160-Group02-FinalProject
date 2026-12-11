/**
 * @file PersistenceManager.h
 * @author TV1 (Vy)
 * @brief Coordinates application-wide binary persistence.
 */

#pragma once

#include <string>

struct ApplicationData;

enum class LoadResult { SUCCESS , FIRST_RUN , FAILED };

class PersistenceManager {
public:
    // Constructors
    explicit PersistenceManager(const std::string& dataDirectory = "data");

    // Persistence Operations
    LoadResult loadAll(ApplicationData*& data) const;
    bool saveAll(const ApplicationData& data) const;

private:
    // Private Helpers
    LoadResult inspectDataset() const;

    // Private Members
    std::string m_dataDirectory;
};
