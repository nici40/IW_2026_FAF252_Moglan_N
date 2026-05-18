#pragma once
#include <string>

enum class TenderStatus {
    DRAFT       = 0,
    PUBLISHED   = 1,
    EVALUATION  = 2,
    AWARDED     = 3,
    ARCHIVED    = 4
};

struct Tender {
    int           id             = 0;
    std::string   title;
    std::string   description;
    double        budget         = 0.0;
    std::string   deadline;
    TenderStatus  status         = TenderStatus::DRAFT;
    int           creatorId      = 0;
    double        weightPrice    = 0.4;
    double        weightQuality  = 0.4;
    double        weightDelivery = 0.2;
    std::string   createdAt;
};
