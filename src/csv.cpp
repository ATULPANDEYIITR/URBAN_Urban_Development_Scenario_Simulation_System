#include "urban/csv.hpp"

#include <stdexcept>

namespace urban {

std::vector<CsvRow> parse_csv(std::istream& input) {
    std::vector<CsvRow> rows;
    CsvRow row;
    std::string field;
    bool in_quotes = false;
    bool quote_closed = false;
    bool saw_anything = false;

    char character = '\0';
    while (input.get(character)) {
        saw_anything = true;

        if (in_quotes) {
            if (character == '"') {
                if (input.peek() == '"') {
                    input.get(character);
                    field.push_back('"');
                } else {
                    in_quotes = false;
                    quote_closed = true;
                }
            } else {
                field.push_back(character);
            }
            continue;
        }

        if (quote_closed) {
            if (character == ',') {
                row.push_back(field);
                field.clear();
                quote_closed = false;
            } else if (character == '\n') {
                row.push_back(field);
                rows.push_back(row);
                row.clear();
                field.clear();
                quote_closed = false;
            } else if (character == '\r') {
                if (input.peek() == '\n') {
                    input.get(character);
                }
                row.push_back(field);
                rows.push_back(row);
                row.clear();
                field.clear();
                quote_closed = false;
            } else if (character != ' ' && character != '\t') {
                throw std::runtime_error("unexpected character after a closing CSV quote");
            }
            continue;
        }

        if (character == '"') {
            if (!field.empty()) {
                throw std::runtime_error("CSV quote found inside an unquoted field");
            }
            in_quotes = true;
        } else if (character == ',') {
            row.push_back(field);
            field.clear();
        } else if (character == '\n') {
            row.push_back(field);
            rows.push_back(row);
            row.clear();
            field.clear();
        } else if (character == '\r') {
            if (input.peek() == '\n') {
                input.get(character);
            }
            row.push_back(field);
            rows.push_back(row);
            row.clear();
            field.clear();
        } else {
            field.push_back(character);
        }
    }

    if (in_quotes) {
        throw std::runtime_error("CSV input ended inside a quoted field");
    }

    if (saw_anything && (!row.empty() || !field.empty() || quote_closed)) {
        row.push_back(field);
        rows.push_back(row);
    }

    return rows;
}

}  // namespace urban
