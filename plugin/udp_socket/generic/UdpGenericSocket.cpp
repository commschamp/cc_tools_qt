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

#include "UdpGenericSocket.h"

#include <QtCore/QtGlobal>
#include <QtNetwork/QHostAddress>
#include <QtNetwork/QNetworkInterface>

#include <cassert>
#include <iostream>

namespace cc_tools_qt
{

namespace plugin
{

namespace
{

const QString DefaultHost("127.0.0.1");

const QString& udpFromProp()
{
    static const QString Str("udp.from");
    return Str;
}

const QString& udpToProp()
{
    static const QString Str("udp.to");
    return Str;
}

const QString& udpBroadcastProp()
{
    static const QString Str("udp.broadcast");
    return Str;
}

const QString& udpBroadcastMaskProp()
{
    static const QString Str("udp.broadcast_mask");
    return Str;
}

const QString& udpBroadcastTtlProp()
{
    static const QString Str("udp.broadcast_ttl");
    return Str;
}

const QString& udpBroadcastRadiusProp()
{
    static const QString Str("udp.broadcast_radius");
    return Str;
}

const QString& udpHostProp()
{
    static const QString Str("udp.host");
    return Str;
}

const QString& udpPortProp()
{
    static const QString Str("udp.port");
    return Str;
}

const QString& udpLocalPortProp()
{
    static const QString Str("udp.local_port");
    return Str;
}

const QString& networkHostProp()
{
    static const QString Str("network.host");
    return Str;
}

const QString& networkPortProp()
{
    static const QString Str("network.port");
    return Str;
}

const QString& networkLocalPortProp()
{
    static const QString Str("network.local_port");
    return Str;
}

const QString& networkBroadcastProp()
{
    static const QString Str("network.broadcast");
    return Str;
}

const QString& networkBroadcastMaskProp()
{
    static const QString Str("network.broadcast_mask");
    return Str;
}

const QString& networkBroadcastTtlProp()
{
    static const QString Str("network.broadcast_ttl");
    return Str;
}

const QString& networkBroadcastRadiusProp()
{
    static const QString Str("network.broadcast_radius");
    return Str;
}

bool isMulticastAddress(const QString &addr) {
    auto tokens = addr.split(".");
    if (tokens.size() != 4) {
        // Not ipv4
        return false;
    }

    bool ok = false;
    auto first = tokens[0].toUInt(&ok);
    if (!ok) {
        return false;
    }

    return (224 <= first) && (first <= 239);
}

}  // namespace

UdpGenericSocket::UdpGenericSocket()
{
    connect(
        &m_socket, &QUdpSocket::disconnected,
        this, &UdpGenericSocket::socketDisconnected);
    connect(
        &m_socket, &QUdpSocket::readyRead,
        this, &UdpGenericSocket::readFromSocket);
    connect(
        &m_socket, &QUdpSocket::errorOccurred,
        this, &UdpGenericSocket::socketErrorOccurred);
    connect(
        &m_socket, &QUdpSocket::stateChanged,
        this, &UdpGenericSocket::socketStateChanged);
}

UdpGenericSocket::~UdpGenericSocket() noexcept
{
    m_socket.blockSignals(true);
}

bool UdpGenericSocket::socketConnectImpl()
{
    if ((!m_host.isEmpty()) && (m_port == 0)) {
        static const QString Error =
            "Remote port must be greater than 0.";
        reportError(Error);
        return false;
    }

    if ((m_host.isEmpty()) && (m_localPort == 0)) {
        static const QString Error =
            "If no remote host specified, provide a local port information.";
        reportError(Error);
        return false;
    }

    assert(!m_socket.isOpen());
    m_running = true;
    m_multicast = isMulticastAddress(m_host);

    do {
        if (m_localPort == 0) {
            break;
        }

        if (!bindSocket(m_socket)) {
            reportError("Failed to bind UDP socket to port " + QString("%1").arg(m_localPort));
        }

    } while (false);

    do {
        if (m_host.isEmpty()) {
            break;
        }

        if (!m_multicast) {
            m_socket.connectToHost(m_host, m_port);
            if (!m_socket.waitForConnected()) {
                reportError("Failed to connect UDP socket to " + QString("%1:%2").arg(m_host).arg(m_port));
            }

            if (0 < getDebugOutputLevel()) {
                std::cout << "[DEBUG]: Connected to: " << m_host.toStdString() << ":" << m_port << std::endl;
            }

            break;
        }

        QNetworkInterface netInterface;
        assert(!netInterface.isValid());
        if (!m_interface.isEmpty()) {
            netInterface = QNetworkInterface::interfaceFromName(m_interface);
        }

        if (!netInterface.isValid()) {
            if (0 < getDebugOutputLevel()) {
                std::cout << "[DEBUG]: Joining multicast group: " << m_host.toStdString() << " on default interface" << std::endl;
            }

            if (!m_socket.joinMulticastGroup(QHostAddress(m_host))) {
                reportError("Failed to join multicast group " + m_host);
            }
            break;
        }

        if (0 < getDebugOutputLevel()) {
            std::cout << "[DEBUG]: Joining multicast group: " << m_host.toStdString() << " on interface " << m_interface.toStdString() << std::endl;
        }

        if (!m_socket.joinMulticastGroup(QHostAddress(m_host), netInterface)) {
            reportError("Failed to join multicast group " + m_host);
        }
    } while (false);

    do {
        if (m_defaultTtl != 0) {
            break;
        }

        auto ttlVal = m_socket.socketOption(QUdpSocket::MulticastTtlOption);
        if (ttlVal.isValid() && ttlVal.canConvert<int>()) {
            m_defaultTtl = ttlVal.value<int>();
            break;
        }

        static const int DefaultTtl = 64;
        std::cerr << "WARNING: Failed to retrieve default TTL value, assuming " << DefaultTtl << std::endl;
        m_defaultTtl = DefaultTtl;
    } while (false);

    return true;
}

void UdpGenericSocket::socketDisconnectImpl()
{
    do {
        if (!m_multicast) {
            break;
        }

        m_multicast = false;

        QNetworkInterface netInterface;
        assert(!netInterface.isValid());
        if (!m_interface.isEmpty()) {
            netInterface = QNetworkInterface::interfaceFromName(m_interface);
        }

        if (!netInterface.isValid()) {
            if (0 < getDebugOutputLevel()) {
                std::cout << "[DEBUG]: Leaving multicast group " << m_host.toStdString() << " on default interface" << std::endl;
            }

            m_socket.leaveMulticastGroup(QHostAddress(m_host));
            break;
        }

        if (0 < getDebugOutputLevel()) {
            std::cout << "[DEBUG]: Leaving multicast group " << m_host.toStdString() << " on interface " << m_interface.toStdString() << std::endl;
        }

        m_socket.leaveMulticastGroup(QHostAddress(m_host), netInterface);
    } while (false);

    m_socket.blockSignals(true);
    m_socket.close();
    m_running = false;
    m_socket.blockSignals(false);
}

void UdpGenericSocket::sendDataImpl(ToolsDataInfoPtr dataPtr)
{
    assert(dataPtr);
    QString from =
        m_socket.localAddress().toString() + ':' +
                    QString("%1").arg(m_socket.localPort());
    dataPtr->m_extraProperties.insert(udpFromProp(), from);

    do {
        bool broadcastRequested = false;
        static const QString* BroadcastProps[] = {
            &networkBroadcastProp(),
            &udpBroadcastProp(),
        };

        for (auto* s : BroadcastProps) {
            assert(s != nullptr);
            auto broadcastVar = dataPtr->m_extraProperties.value(*s);
            if (broadcastVar.isValid() && broadcastVar.canConvert<bool>()) {
                broadcastRequested = broadcastVar.value<bool>();
            }
        }

        if ((!broadcastRequested) ||
            (!m_socket.isOpen()) ||
            (m_port == 0)) {
            break;
        }

        auto broadcastMask = m_broadcastMask;
        static const QString* BroadcastMaskProps[] = {
            &networkBroadcastMaskProp(),
            &udpBroadcastMaskProp(),
        };

        for (auto* s : BroadcastMaskProps) {
            assert(s != nullptr);
            auto broadcastMaskVar = dataPtr->m_extraProperties.value(*s);
            if (broadcastMaskVar.isValid() && broadcastMaskVar.canConvert<QString>()) {
                broadcastMask = broadcastMaskVar.toString();
            }
        }

        auto broadcastTtl = m_defaultTtl;
        static const QString* BroadcastTtlProps[] = {
            &networkBroadcastRadiusProp(),
            &networkBroadcastTtlProp(),
            &udpBroadcastRadiusProp(),
            &udpBroadcastTtlProp(),
        };

        for (auto* s : BroadcastTtlProps) {
            assert(s != nullptr);
            auto broadcastTtlVar = dataPtr->m_extraProperties.value(*s);
            if (broadcastTtlVar.isValid() && broadcastTtlVar.canConvert<int>()) {
                broadcastTtl = broadcastTtlVar.value<int>();
            }
        }

        if (broadcastTtl != 0) {
            m_socket.setSocketOption(QUdpSocket::MulticastTtlOption, broadcastTtl);
        }

        std::size_t writtenCount = 0;
        while (writtenCount < dataPtr->m_data.size()) {
            auto remSize = static_cast<qint64>(dataPtr->m_data.size() - writtenCount);
            auto count =
                m_socket.writeDatagram(
                    reinterpret_cast<const char*>(&dataPtr->m_data[writtenCount]),
                    remSize,
                    QHostAddress(broadcastMask),
                    m_port);

            if (count < 0) {
                return;
            }

            writtenCount += static_cast<std::size_t>(count);
        }

        QString to =
            QHostAddress(QHostAddress::Broadcast).toString() + ':' +
                        QString("%1").arg(m_port);

        dataPtr->m_extraProperties.insert(udpToProp(), to);
        return;
    } while (false);

    if (!m_socket.isOpen()) {
        if (1 < getDebugOutputLevel()) {
            std::cout << "[ERROR]: Socket is not open cannot send data" << std::endl;
        }
        return;
    }

    if (m_defaultTtl != 0) {
        m_socket.setSocketOption(QUdpSocket::MulticastTtlOption, m_defaultTtl);
    }

    std::size_t writtenCount = 0;
    while (writtenCount < dataPtr->m_data.size()) {
        auto remSize = static_cast<qint64>(dataPtr->m_data.size() - writtenCount);
        qint64 count = 0;

        if (m_multicast) {
            if (2 < getDebugOutputLevel()) {
                std::cout << "[DEBUG]: Multicast send of " << remSize << " bytes " << std::endl;
            }

            count = m_socket.writeDatagram(
                reinterpret_cast<const char*>(&dataPtr->m_data[writtenCount]),
                remSize,
                QHostAddress(m_host),
                m_port);
        } else {
            if (2 < getDebugOutputLevel()) {
                std::cout << "[DEBUG]: Unicast send of " << remSize << " bytes " << std::endl;
            }

            count = m_socket.write(
                reinterpret_cast<const char*>(&dataPtr->m_data[writtenCount]),
                remSize);
        }

        if (count < 0) {
            return;
        }

        writtenCount += static_cast<std::size_t>(count);
    }

    QString to;
    if (m_multicast) {
        to = m_host + ':' + QString("%1").arg(m_port);
    } else {
        to = m_socket.peerAddress().toString() + ':' + QString("%1").arg(m_socket.peerPort());
    }

    dataPtr->m_extraProperties.insert(udpToProp(), to);
}

void UdpGenericSocket::applyInterPluginConfigImpl(const QVariantMap& props)
{
    bool updated = false;
    static const QString* HostProps[] = {
        &networkHostProp(),
        &udpHostProp(),
    };

    for (auto* p : HostProps) {
        auto var = props.value(*p);
        if ((var.isValid()) && (var.canConvert<QString>())) {
            setHost(var.value<QString>());
            updated = true;
        }
    }

    static const QString* PortProps[] = {
        &networkPortProp(),
        &udpPortProp(),
    };

    for (auto* p : PortProps) {
        auto var = props.value(*p);
        if ((var.isValid()) && (var.canConvert<int>())) {
            setPort(static_cast<PortType>(var.value<int>()));
            updated = true;
        }
    }

    static const QString* ProxyPortProps[] = {
        &networkLocalPortProp(),
        &udpLocalPortProp(),
    };

    for (auto* p : ProxyPortProps) {
        auto var = props.value(*p);
        if ((var.isValid()) && (var.canConvert<int>())) {
            setPort(static_cast<PortType>(var.value<int>()));
            updated = true;
        }
    }

    static const QString* BroadcastMasksProps[] = {
        &networkBroadcastMaskProp(),
        &udpBroadcastMaskProp(),
    };

    for (auto* p : BroadcastMasksProps) {
        auto var = props.value(*p);
        if ((var.isValid()) && (var.canConvert<QString>())) {
            setBroadcastMask(var.value<QString>());
            updated = true;
        }
    }

    if (updated) {
        emit sigConfigChanged();
    }
}

void UdpGenericSocket::socketDisconnected()
{
    reportDisconnected();
}

void UdpGenericSocket::readFromSocket()
{
    while (m_socket.hasPendingDatagrams()) {
        QHostAddress senderAddress;
        quint16 senderPort;

        auto dataPtr = makeDataInfo();
        dataPtr->m_timestamp = ToolsDataInfo::TimestampClock::now();
        dataPtr->m_data.resize(static_cast<std::size_t>(m_socket.pendingDatagramSize()));
        m_socket.readDatagram(
            reinterpret_cast<char*>(&dataPtr->m_data[0]),
            static_cast<qint64>(dataPtr->m_data.size()),
            &senderAddress,
            &senderPort);

        QString from =
            senderAddress.toString() + ':' +
                        QString("%1").arg(senderPort);
        QString to =
            m_socket.localAddress().toString() + ':' +
                        QString("%1").arg(m_socket.localPort());

        dataPtr->m_extraProperties.insert(udpFromProp(), from);
        dataPtr->m_extraProperties.insert(udpToProp(), to);
        dataPtr->m_extraProperties.insert(dataOriginPropName(), from);
        dataPtr->m_extraProperties.insert(dataDestPropName(), to);

        reportDataReceived(std::move(dataPtr));

        if ((m_socket.state() != QUdpSocket::ConnectedState) && (!m_multicast)) {
            m_socket.connectToHost(senderAddress, senderPort);
            m_socket.waitForConnected();
            assert(m_socket.isOpen());
            assert(m_socket.state() == QUdpSocket::ConnectedState);
        }
    }
}

void UdpGenericSocket::socketErrorOccurred([[maybe_unused]] QAbstractSocket::SocketError err)
{
    std::cout << "ERROR: UDP Socket: " << m_socket.errorString().toStdString() << std::endl;
}

void UdpGenericSocket::socketStateChanged(QAbstractSocket::SocketState socketState)
{
    if (1 < getDebugOutputLevel()) {
        std::cout << "[DEBUG]: Socket state changed to: " << socketState << std::endl;
    }
}

bool UdpGenericSocket::bindSocket(QUdpSocket& socket)
{
    QHostAddress addr(QHostAddress::AnyIPv4);
    do {
        if (m_interface.isEmpty()) {
            break;
        }

        auto interface = QNetworkInterface::interfaceFromName(m_interface);
        if (!interface.isValid()) {
            if (0 < getDebugOutputLevel()) {
                std::cout << "[ERROR]: Unknown interface: " << m_interface.toStdString() << std::endl;
            }

            break;
        }

        auto addresses = interface.addressEntries();
        if (addresses.isEmpty()) {
            if (0 < getDebugOutputLevel()) {
                std::cout << "[ERROR]: No addresses assigned for interface: " << m_interface.toStdString() << std::endl;
            }

            break;
        }

        addr = addresses.front().ip();
    } while (false);

    if (0 < getDebugOutputLevel()) {
        std::cout << "[DEBUG]: Bind address is: " << addr.toString().toStdString() << std::endl;
    }

    if (!socket.bind(addr, m_localPort, QUdpSocket::ShareAddress)) {
        return false;
    }

    return socket.open(QUdpSocket::ReadWrite);
}

} // namespace plugin

} // namespace cc_tools_qt
