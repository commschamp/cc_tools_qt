//
// Copyright 2016 - 2026 (C). Alex Robenko. All rights reserved.
//
// SPDX-License-Identifier: GPL-3.0-or-later
//

// This file is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.

/// @file
/// @brief Contains definition of Strings message and its fields.

#pragma once

#include "comms/fields.h"
#include "comms/MessageBase.h"
#include "demo/MsgId.h"
#include "demo/FieldBase.h"
#include "demo/DefaultOptions.h"

namespace demo
{

namespace message
{

/// @brief Accumulates details of all the Strings message fields.
/// @tparam TOpt Extra options
/// @see Strings
template <typename TOpt = demo::DefaultOptions>
struct StringsFields
{
    /// @brief String that uses 1 byte size prefix
    class field1 : public
        comms::field::String<
            demo::FieldBase,
            typename TOpt::message::StringsFields::field1,
            comms::option::def::HasName,
            comms::option::def::SequenceSizeFieldPrefix<
                comms::field::IntValue<
                    demo::FieldBase,
                    std::uint8_t
                >
            >
        >
    {
    public:
        static const char* name()
        {
            return "field1";
        }
    };

    /// @brief String that is zero terminated
    class field2 : public
        comms::field::String<
            demo::FieldBase,
            typename TOpt::message::StringsFields::field2,
            comms::option::def::HasName,
            comms::option::def::SequenceTerminationFieldSuffix<
                comms::field::IntValue<
                    demo::FieldBase,
                    std::uint8_t,
                    comms::option::def::FailOnInvalid<>,
                    comms::option::def::ValidNumValue<0>
                >
            >
        >
    {
    public:
        static const char* name()
        {
            return "field2";
        }
    };

    /// @brief Fixed size of 6 characters string
    class field3 : public
        comms::field::String<
            demo::FieldBase,
            typename TOpt::message::StringsFields::field3,
            comms::option::def::SequenceFixedSize<6>,
            comms::option::def::HasName
        >
    {
    public:
        static const char* name()
        {
            return "field3";
        }
    };

    /// @brief All the fields bundled in std::tuple.
    using All = std::tuple<
        field1,
        field2,
        field3
    >;
};

/// @brief Accumulates various string fields.
/// @details Inherits from
///     @b comms::MessageBase
///     while providing @b TMsgBase as common interface class as well as
///     various implementation options. @n
///     See @ref StringsFields for definition of the fields this message contains.
/// @tparam TOpt Extra options
template <typename TMsgBase, typename TOpt = demo::DefaultOptions>
class Strings : public
    comms::MessageBase<
        TMsgBase,
        typename TOpt::message::Strings,
        comms::option::def::StaticNumIdImpl<MsgId_Strings>,
        comms::option::def::FieldsImpl<typename StringsFields<TOpt>::All>,
        comms::option::def::MsgType<Strings<TMsgBase, TOpt> >,
        comms::option::def::HasName
    >
{
    // Required for compilation with gcc earlier than v5.0,
    // later versions don't require this type definition.
    using Base =
        comms::MessageBase<
            TMsgBase,
            typename TOpt::message::Strings,
            comms::option::def::StaticNumIdImpl<MsgId_Strings>,
            comms::option::def::FieldsImpl<typename StringsFields<TOpt>::All>,
            comms::option::def::MsgType<Strings<TMsgBase, TOpt> >,
            comms::option::def::HasName
        >;

    static const bool AreFieldsVersionDependent = Base::areFieldsVersionDependent();
    static_assert(!AreFieldsVersionDependent, "Fields mustn't be version dependent");
public:

    /// @brief Allow access to internal fields.
    /// @details See definition of @b COMMS_MSG_FIELDS_NAMES macro
    ///     related to @b comms::MessageBase class from COMMS library
    ///     for details.
    ///
    COMMS_MSG_FIELDS_NAMES(field1, field2, field3);

    // Check serialisation lengths
    // For some reason VS2015 compiler fails when call to doMinLength()
    // is performed inside static_assert.
    static const std::size_t MsgMinLen = Base::doMinLength();
    static_assert(MsgMinLen == 8, "Unexpected min serialisation length");

    /// @brief Default constructor
    Strings() = default;

    /// @brief Copy constructor
    Strings(const Strings&) = default;

    /// @brief Move constructor
    Strings(Strings&& other) = default;

    /// @brief Destructor
    ~Strings() noexcept = default;

    /// @brief Copy assignment
    Strings& operator=(const Strings&) = default;

    /// @brief Move assignment
    Strings& operator=(Strings&&) = default;

    /// @brief Name of the message.
    static const char* doName()
    {
        return "Strings";
    }
};

}  // namespace message

}  // namespace demo

