/* SPDX-License-Identifier: Apache-2.0 */

/**
 * @file    ObjParser.cppm
 * @brief
 *
 * @date    29/10/2026
 *
 * @copyright Copyright (c) 2026 The Project Contributors
 */
module;
#include "diagnostic/assert.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
export module assets.obj_parser;
import core.log;
import core.types;

struct Token
{
    std::int32_t pos_index = 0;
    std::int32_t tex_index = 0;
    std::int32_t normal_index = 0;
    bool operator==(const Token &other) const noexcept
    {
        return pos_index == other.pos_index && tex_index == other.tex_index && normal_index == other.normal_index;
    }
};

struct TokenHasher
{
    static std::uint64_t operator()(const Token &token) noexcept
    {
        ENGINE_ASSERT(token.normal_index <= 0x1FFFFF || token.tex_index <= 0x1FFFFF || token.pos_index <= 0x1FFFFF);
        return (static_cast<std::uint64_t>(token.normal_index) << 42 |
                static_cast<std::uint64_t>(token.tex_index) << 21 | static_cast<std::uint64_t>(token.pos_index));
    }
};
std::int32_t parse_index(std::string_view part) noexcept
{
    if (part.size() == 0)
    {
        return 0;
    }
    std::int32_t index = 0;
    std::from_chars(part.data(), part.data() + part.size(), index);
    return index;
}

std::string_view take_until(char delim, std::string_view &sv) noexcept
{
    std::size_t index = sv.find(delim);
    if (index == std::string_view::npos)
    {
        return std::exchange(sv, {});
    }
    std::string_view result = sv.substr(0, index);
    sv.remove_prefix(index + 1);
    return result;
}

Token parse_token(std::string_view token_string) noexcept
{
    Token token;
    auto position = take_until('/', token_string);
    token.pos_index = parse_index(position);
    auto texcoord = take_until('/', token_string);
    token.tex_index = parse_index(texcoord);
    auto normal = take_until('/', token_string);
    token.normal_index = parse_index(normal);
    return token;
}

export namespace assets
{
struct MeshData
{
    std::vector<core::Vertex> vertices;
    std::vector<core::vertex_index> indices;
};

class ObjParser
{
  public:
    [[nodiscard]] static MeshData parse(const std::filesystem::path &path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open())
        {
            core::diagnostics::log_error("Failed to open the File! File path: {}", path.string().c_str());
            return {};
        }

        MeshData data;
        std::unordered_map<Token, core::vertex_index, TokenHasher> map;

        std::vector<core::position_t> positions;
        std::vector<core::normal_t> normals;
        std::vector<core::textcoord_t> textcoords;
        // інвалідні індекси, що б не перевіряти їх чи вони не npos
        positions.push_back({0.F, 0.F, 0.F});
        normals.push_back({0.F, 0.F, 0.F});
        textcoords.push_back({0.F, 0.F});

        std::string line;
        while (std::getline(file, line))
        {
            std::istringstream stream(line);
            std::string tag;
            stream >> tag;
            if (tag == "v")
            {
                core::position_t pos;
                stream >> pos.x;
                stream >> pos.y;
                stream >> pos.z;
                positions.push_back(pos);
            }
            if (tag == "vn")
            {
                core::normal_t normal;
                stream >> normal.x;
                stream >> normal.y;
                stream >> normal.z;
                normals.push_back(normal);
            }
            if (tag == "vt")
            {
                core::textcoord_t textcoord;
                float buffer_y = 0;
                stream >> textcoord.x;
                stream >> buffer_y;
                textcoord.y = 1 - buffer_y;
                textcoords.push_back(textcoord);
            }
            if (tag == "f")
            {
                auto tokens_line = stream.view();
                tokens_line.remove_prefix(2);
                size_t current_offset = 0;
                std::vector<Token> tokens;
                while (current_offset != tokens_line.size())
                {
                    size_t token_start = current_offset;
                    size_t token_end = tokens_line.find(' ', current_offset);
                    if (token_end == std::string::npos)
                    {
                        if (current_offset >= tokens_line.size())
                        {
                            break;
                        }
                        token_end = tokens_line.size() + 1;
                    }
                    current_offset = token_end + 1;
                    std::string_view token_string = tokens_line.substr(token_start, token_end - token_start);
                    auto token = parse_token(token_string);
                    tokens.push_back(token);
                }

                auto get_or_add_vertex = [&](const Token &token) {
                    core::vertex_index index = 0;
                    auto it = map.find(token);
                    if (it == map.end())
                    {
                        data.vertices.push_back({.position = positions[token.pos_index],
                                                 .normal = normals[token.normal_index],
                                                 .textcoord = textcoords[token.tex_index]});
                        map.emplace(token, data.vertices.size() - 1);
                        index = data.vertices.size() - 1;
                    }
                    else
                    {
                        index = it->second;
                    }
                    return index;
                };

                core::vertex_index main_vertex_index = get_or_add_vertex(tokens[0]);
                for (size_t i = 1; i < tokens.size() - 1; i++)
                {
                    core::vertex_index index1 = get_or_add_vertex(tokens[i]);
                    core::vertex_index index2 = get_or_add_vertex(tokens[i + 1]);
                    data.indices.push_back(main_vertex_index);
                    data.indices.push_back(index1);
                    data.indices.push_back(index2);
                }
            }
        }
        return data;
    }
};
} // namespace assets
