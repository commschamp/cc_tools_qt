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

#include "RawDataProtocol.h"

#include "RawDataProtocolFrame.h"

namespace cc_tools_qt
{

namespace plugin
{

namespace raw_data_protocol
{

namespace cc_plugin
{

RawDataProtocol::RawDataProtocol() : Base(std::make_unique<RawDataProtocolFrame>()) {}

RawDataProtocol::~RawDataProtocol() noexcept = default;

const QString& RawDataProtocol::nameImpl() const
{
    static const QString& Str("Raw Data Protocol");
    return Str;
}

cc_tools_qt::ToolsFramePtr RawDataProtocol::createNewFrameImpl()
{
    return std::make_unique<RawDataProtocolFrame>();
}

}  // namespace cc_plugin

}  // namespace raw_data_protocol

}  // namespace plugin

}  // namespace cc_tools_qt
