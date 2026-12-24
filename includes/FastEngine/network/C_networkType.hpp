/*
 * Copyright 2026 Guillaume Guillet
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef _FGE_C_NETWORKTYPE_HPP_INCLUDED
#define _FGE_C_NETWORKTYPE_HPP_INCLUDED

#include "FastEngine/fge_extern.hpp"
#include "C_identity.hpp"
#include "C_packet.hpp"
#include "FastEngine/C_callback.hpp"
#include "FastEngine/C_dataAccessor.hpp"
#include "FastEngine/C_deltaTime.hpp"
#include "FastEngine/C_flag.hpp"
#include "FastEngine/C_propertyList.hpp"
#include "FastEngine/C_vector.hpp"
#include <cmath>
#include <deque>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#define FGE_NET_WAITING_UPDATE_DELAY std::chrono::milliseconds(800)

#define FGE_NET_SMOOTH_DEFAULT_FACTOR 1.5f   ///< Default smooth factor of a NetworkTypeSmooth
#define FGE_NET_SMOOTH_DEFAULT_INTERVAL 0.1f ///< Default estimated time between two received values (s)
#define FGE_NET_SMOOTH_MAX_INTERVAL 0.3f     ///< Above this, the value was not changing and the interval is ignored (s)
#define FGE_NET_SMOOTH_MOVING_FACTOR 1.5f ///< The value is not moving if nothing is received after (interval * factor)
#define FGE_NET_SMOOTH_SETTLE_FACTOR 4.0f ///< Go to the exact value if nothing is received after (interval * factor)

namespace fge
{

class Scene;
class TagList;
class Stateful;

namespace net
{

enum PerClientConfigs : uint32_t
{
    CLIENTCONFIG_MODIFIED_FLAG = 1 << 0,                ///< The value has been modified and must be updated
    CLIENTCONFIG_REQUIRE_EXPLICIT_UPDATE_FLAG = 1 << 1, ///< The client require an explicit update

    CLIENTCONFIG_CUSTOM_FLAG_START = 1 << 2, ///< Custom flags start here

    CLIENTCONFIG_DEFAULT = 0
};

struct PerClientData
{
    inline constexpr PerClientData() = default;
    inline explicit constexpr PerClientData(fge::EnumFlags_t<PerClientConfigs> config) :
            _config(config)
    {}

    fge::EnumFlags<PerClientConfigs> _config{CLIENTCONFIG_DEFAULT};
    std::shared_ptr<void> _data{nullptr};
};

class ClientList;

class FGE_API PerClientSyncContext
{
public:
    using SyncTable = std::unordered_map<Identity, PerClientData, IdentityHash>;

    PerClientSyncContext() = default;
    PerClientSyncContext(PerClientSyncContext const&) = delete;
    PerClientSyncContext(PerClientSyncContext&&) noexcept = default;
    virtual ~PerClientSyncContext() = default;

    PerClientSyncContext& operator=(PerClientSyncContext const&) = delete;
    PerClientSyncContext& operator=(PerClientSyncContext&&) noexcept = default;

    void clear();
    void clientsCheckup(ClientList const& clients,
                        bool force,
                        fge::EnumFlags_t<PerClientConfigs> config = CLIENTCONFIG_DEFAULT);

    void setModificationFlag();
    bool setModificationFlag(Identity const& client);
    bool clearModificationFlag(Identity const& client);
    [[nodiscard]] bool isModified(Identity const& client) const;

    void setRequireExplicitUpdateFlag(Identity const& client);
    [[nodiscard]] bool isRequiringExplicitUpdate(Identity const& client) const;

    PerClientData& newClient(Identity const& client, fge::EnumFlags_t<PerClientConfigs> config = CLIENTCONFIG_DEFAULT);
    void delClient(Identity const& client);

    [[nodiscard]] bool hasClient(Identity const& client) const;

    [[nodiscard]] PerClientData const* getClientData(Identity const& client) const;
    [[nodiscard]] PerClientData* getClientData(Identity const& client);

    [[nodiscard]] SyncTable::const_iterator begin() const;
    [[nodiscard]] SyncTable::iterator begin();
    [[nodiscard]] SyncTable::const_iterator end() const;
    [[nodiscard]] SyncTable::iterator end();

protected:
    virtual void createClientData([[maybe_unused]] std::shared_ptr<void>& ptr) const {}
    virtual void applyClientData([[maybe_unused]] std::shared_ptr<void>& ptr) const {}

private:
    SyncTable g_syncTable; ///< Table of clients and their sync data
};

/**
 * \class NetworkTypeBase
 * \ingroup network
 * \brief Base class for a network type
 *
 * A network type is a class that can be serialized and deserialized by the network.
 *
 * The general idea is to provide a pointer of a variable to a NetworkType class.
 * A clone of the variable type is made internally to be compared with the original one for change detection.
 */
class FGE_API NetworkTypeBase : protected PerClientSyncContext
{
protected:
    NetworkTypeBase() = default;

public:
    ~NetworkTypeBase() override = default;

    /**
     * \brief Get the source pointer that have been used to create this network type
     *
     * \return A pointer to the source object
     */
    virtual void const* getSource() const = 0;

    /**
     * \brief Apply the data packed by the same network type from a server
     *
     * \param pck The packet containing the data
     * \return \b true if the data has been applied, \b false otherwise
     */
    virtual bool applyData(Packet const& pck) = 0;
    /**
     * \brief Pack the data into a packet and reset the modification flag of the identity
     *
     * \param pck The packet to pack the data into
     * \param id The identity of the client to pack the data for
     */
    virtual void packData(Packet& pck, Identity const& id) = 0;
    /**
     * \brief Pack the data without any client identity
     *
     * \param pck The packet to pack the data into
     */
    virtual void packData(Packet& pck) = 0;

    /**
     * \brief Do a clients checkup with the specified client list
     *
     * The first step of the checkup is to add client in a table if they are not already in it
     * and remove clients that are not in the list anymore.
     *
     * Then the checkup check if the value have been modified and apply a modification flag to all clients.
     *
     * \param clients The client list to checkup with
     * \param force \b true to force the checkup from the complete list of clients
     * \return \b true if there was a change in the value, \b false otherwise
     */
    virtual bool clientsCheckup(ClientList const& clients, bool force);

    /**
     * \brief Check if the modification flag is set for the specified client identity
     *
     * \param id The client identity to check
     * \return \b true if the modification flag is set, \b false otherwise
     */
    virtual bool checkClient(Identity const& id) const;
    /**
     * \brief Force the modification flag to be set for the specified client identity
     *
     * \param id The client identity to force the modification flag for
     */
    virtual void forceCheckClient(Identity const& id);
    /**
     * \brief Reset the modification flag for the specified client identity
     *
     * \param id The client identity to reset the modification flag for
     */
    virtual void forceUncheckClient(Identity const& id);
    /**
     * \brief Ask for an explicit update of the value for the specified client identity
     *
     * A network type can discard the explicit update if it is not necessary or unimplemented.
     *
     * \param id The client identity to ask for an explicit update
     */
    virtual void requireExplicitUpdateClient(Identity const& id);

    /**
     * \brief Check if the value have been modified
     *
     * \return \b true if the value have been modified, \b false otherwise
     */
    virtual bool check() const = 0;
    /**
     * \brief Force the value to be modified (even if it is not)
     */
    virtual void forceCheck() = 0;
    /**
     * \brief Remove the forced modification of the value
     */
    virtual void forceUncheck() = 0;
    /**
     * \brief Check if the value is forced to be modified
     *
     * \return \b true if the value is forced to be modified, \b false otherwise
     */
    [[nodiscard]] bool isForced() const;

    /**
     * \brief Check if the network type need to be updated every frame with update()
     *
     * The result must not change during the lifetime of the network type.
     */
    [[nodiscard]] virtual bool isUpdatable() const;
    /**
     * \brief Update the network type, generally called every frame by the Scene
     *
     * \param deltaTime The time since the last update
     */
    virtual void update(fge::DeltaTime const& deltaTime);
    /**
     * \brief Tell that the source has been synchronized without using applyData()
     *
     * This is called by the Scene when an object has been completely unpacked with Object::unpack().
     */
    virtual void resync();

    void clearExplicitUpdateFlag();
    /**
     * \brief Tell that this network type need an explicit update from the server
     */
    void needExplicitUpdate();
    bool isNeedingExplicitUpdate() const;

    void clearWaitingUpdateFlag();
    /**
     * \brief Tell that this network type is waiting for an update
     *
     * When a network type is waiting for an update, it will wait for the next update to be applied until
     * a certain delay (FGE_NET_WAITING_UPDATE_DELAY).
     * After this delay, the network type will automatically request an explicit update.
     *
     * When this method is called, the last update time is reset only if the network type is not already waiting.
     * \see setLastUpdateTime()
     */
    void waitingUpdate();
    bool isWaitingUpdate() const;

    [[nodiscard]] std::chrono::microseconds getLastUpdateTime() const;
    void setLastUpdateTime();

    /**
     * \brief Callback called when the value have been applied
     */
    fge::CallbackHandler<> _onApplied;

protected:
    bool _g_needExplicitUpdate{false};
    bool _g_waitingUpdate{false};
    bool _g_force{false};
    std::chrono::microseconds _g_lastUpdateTime{0};
};

/**
 * \class NetworkType
 * \ingroup network
 * \brief The default network type for most trivial types
 *
 * \tparam T The type of the value
 */
template<class T>
class NetworkType : public NetworkTypeBase
{
public:
    NetworkType(fge::DataAccessor<T> source);
    ~NetworkType() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

private:
    T g_typeCopy;
    fge::DataAccessor<T> g_typeSource;
};

/**
 * \class NetworkTypeScene
 * \ingroup network
 * \brief The network type for a scene
 */
class FGE_API NetworkTypeScene : public NetworkTypeBase
{
public:
    NetworkTypeScene(fge::Scene* source);
    ~NetworkTypeScene() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool clientsCheckup(ClientList const& clients, bool force) override;

    bool checkClient(Identity const& id) const override;
    void forceCheckClient(Identity const& id) override;
    void forceUncheckClient(Identity const& id) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

private:
    fge::Scene* g_typeSource;
};

/**
 * \class NetworkTypeTag
 * \ingroup network
 * \brief The network type for a tag
 */
class FGE_API NetworkTypeTag : public NetworkTypeBase
{
public:
    NetworkTypeTag(fge::TagList* source, std::string tag);
    ~NetworkTypeTag() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

private:
    fge::TagList* g_typeSource;
    std::string g_tag;
};

/**
 * \class NetworkTypeStateful
 * \ingroup network
 * \brief The network type for the main state machine of a Stateful object
 *
 * Only the last state is synchronized. A received state is applied through
 * Stateful::onNetworkStateTransition() and Stateful::_onNetworkStateChange (not the local callbacks).
 */
class FGE_API NetworkTypeStateful : public NetworkTypeBase
{
public:
    using IndexType = uint16_t;

    explicit NetworkTypeStateful(fge::Stateful* source);
    ~NetworkTypeStateful() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

    /**
     * \brief Pack the current state, useful in Object::pack() for the initial synchronization
     */
    static void PackState(Packet& pck, fge::Stateful const& stateful);
    /**
     * \brief Unpack and apply a state packed with PackState(), useful in Object::unpack()
     *
     * \return \b false if the packet could not be read
     */
    static bool UnpackState(Packet const& pck, fge::Stateful& stateful);

private:
    fge::Stateful* g_typeSource;
    std::size_t g_stateCopy;
};

/**
 * \struct SmoothLinearTraits
 * \ingroup network
 * \brief The operations needed by NetworkTypeSmooth for a linear value (float, fge::Vector2f)
 */
template<class T>
struct SmoothLinearTraits
{
    [[nodiscard]] static T difference(T const& from, T const& to) { return to - from; }
    [[nodiscard]] static T advance(T const& value, T const& step) { return value + step; }
    [[nodiscard]] static float length(T const& difference);
    [[nodiscard]] static bool isFinite(T const& value);
};
/**
 * \struct SmoothAngleTraits
 * \ingroup network
 * \brief The operations needed by NetworkTypeSmooth for an angle in degree (always use the shortest turn)
 */
struct SmoothAngleTraits
{
    [[nodiscard]] static float difference(float from, float to);
    [[nodiscard]] static float advance(float value, float step);
    [[nodiscard]] static float length(float difference) { return std::abs(difference); }
    [[nodiscard]] static bool isFinite(float value) { return std::isfinite(value); }
};

/**
 * \class NetworkTypeSmooth
 * \ingroup network
 * \brief The network type for a value that must move smoothly between two network updates
 *
 * When a value is received, the error between the local value and the received one is computed :
 *  - if the error is greater or equal to the error range, the received value is directly applied (teleport).
 *  - otherwise the error is absorbed gradually by update(), during the estimated time between
 *    two network updates multiplied by the smooth factor.
 *
 * As only the error is absorbed, the value can also be moved by a local simulation (prediction).
 * The server only send a value when it has changed, so if nothing has been received for a while
 * the value is moved to the exact last received value.
 *
 * update() is automatically called by the Scene before the update of the object,
 * see Object::_netControlFlags in order to disable this behavior.
 *
 * On the server side, this type act like a regular NetworkType.
 *
 * \tparam T The type of the value
 * \tparam TTraits The operations used on the value
 */
template<class T, class TTraits>
class NetworkTypeSmooth : public NetworkTypeBase
{
public:
    /**
     * \param source The accessor of the value
     * \param errorRange The error from which the received value is directly applied
     * \param smoothFactor The smooth factor, see setSmoothFactor()
     */
    NetworkTypeSmooth(fge::DataAccessor<T> source,
                      float errorRange,
                      float smoothFactor = FGE_NET_SMOOTH_DEFAULT_FACTOR);
    ~NetworkTypeSmooth() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

    [[nodiscard]] bool isUpdatable() const override;
    void update(fge::DeltaTime const& deltaTime) override;
    void resync() override;

    T const& getCache() const;
    void setErrorRange(float range);
    float getErrorRange() const;

    /**
     * \brief Set the smooth factor
     *
     * An error is absorbed during (time between two network updates * factor).
     * A greater factor better hides the network jitter but increases the delay of the value.
     *
     * \param factor The smooth factor, 1 is the minimal delay
     */
    void setSmoothFactor(float factor);
    [[nodiscard]] float getSmoothFactor() const;

    /**
     * \brief Get the last received value
     */
    [[nodiscard]] T const& getTarget() const;
    /**
     * \brief Get the difference between the two last received values
     *
     * Useful to know the direction of a remote object.
     */
    [[nodiscard]] T const& getLastDisplacement() const;
    /**
     * \brief Check if the value is moving according to the network
     *
     * This stay \b true between two network updates, so it can be safely used to choose an animation.
     *
     * \return \b true if the last received values are different and if the value is still absorbing an error
     * or if a new value is expected soon
     */
    [[nodiscard]] bool isMoving() const;
    /**
     * \brief Get the estimated time between two network updates
     */
    [[nodiscard]] std::chrono::duration<float> getUpdateInterval() const;

private:
    enum class States : uint8_t
    {
        EMPTY,     ///< Nothing is known, the next received value is directly applied
        SYNCED,    ///< The source is synchronized but nothing has been received, the source is not touched
        SMOOTHING, ///< The error is being absorbed
        SETTLED    ///< The error have been absorbed
    };

    T g_typeCopy;
    fge::DataAccessor<T> g_typeSource;
    float g_errorRange;
    float g_smoothFactor;

    T g_target;                                        ///< Last received value
    T g_lastDisplacement{};                            ///< Difference between the two last received values
    T g_error{};                                       ///< Error that still need to be absorbed
    float g_errorTime{0.0f};                           ///< Remaining time to absorb the error (s)
    float g_receiveTime{0.0f};                         ///< Time since the last received value (s)
    float g_interval{FGE_NET_SMOOTH_DEFAULT_INTERVAL}; ///< Estimated time between two received values (s)
    States g_state{States::EMPTY};
};

/**
 * \brief A smooth network type for a vector2 float (useful for position)
 * \ingroup network
 */
using NetworkTypeSmoothVec2Float = NetworkTypeSmooth<fge::Vector2f, SmoothLinearTraits<fge::Vector2f>>;
/**
 * \brief A smooth network type for a float, for an angle use NetworkTypeSmoothAngle
 * \ingroup network
 */
using NetworkTypeSmoothFloat = NetworkTypeSmooth<float, SmoothLinearTraits<float>>;
/**
 * \brief A smooth network type for an angle in degree, always use the shortest turn (359 -> 1 is a turn of 2 degrees)
 * \ingroup network
 */
using NetworkTypeSmoothAngle = NetworkTypeSmooth<float, SmoothAngleTraits>;

/**
 * \class NetworkTypeProperty
 * \ingroup network
 * \brief The network type for a property
 *
 * \tparam T The type of the property
 */
template<class T>
class NetworkTypeProperty : public NetworkTypeBase
{
public:
    NetworkTypeProperty(fge::Property* source);
    ~NetworkTypeProperty() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

private:
    fge::Property* g_typeSource;
};

/**
 * \class NetworkTypePropertyList
 * \ingroup network
 * \brief The network type for a property inside a list
 *
 * \tparam T The type of the property
 */
template<class T>
class NetworkTypePropertyList : public NetworkTypeBase
{
public:
    NetworkTypePropertyList(fge::PropertyList* source, std::string const& vname);
    ~NetworkTypePropertyList() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

    std::string const& getValueName() const;

private:
    fge::PropertyList* g_typeSource;
    std::string g_vname;
};

/**
 * \class NetworkTypeManual
 * \ingroup network
 * \brief The network type for a trivial type but triggered manually
 *
 * \tparam T The type of the value
 */
template<class T>
class NetworkTypeManual : public NetworkTypeBase
{
public:
    NetworkTypeManual(T* source);
    ~NetworkTypeManual() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

    void trigger();

private:
    T* g_typeSource;
    bool g_trigger;
};

template<class T>
class RecordedVector;

template<class T>
Packet& operator<<(Packet& pck, RecordedVector<T> const& vec);
template<class T>
Packet const& operator>>(Packet const& pck, RecordedVector<T>& vec);

enum class RecordedEventTypes : uint8_t
{
    ADD,
    REMOVE,
    REMOVE_ALL,
    MODIFY
};
struct RecordedEvent
{
    RecordedEventTypes _type;
    SizeType _index;
};

inline Packet& operator<<(Packet& pck, RecordedEvent const& event);
inline Packet const& operator>>(Packet const& pck, RecordedEvent& event);

template<class T>
class RecordedVector
{
public:
    using const_iterator = typename std::vector<T>::const_iterator;
    using iterator = typename std::vector<T>::iterator;
    using const_reverse_iterator = typename std::vector<T>::const_reverse_iterator;
    using const_reference = typename std::vector<T>::const_reference;
    using reference = typename std::vector<T>::reference;

    using EventQueue = std::vector<RecordedEvent>;

    RecordedVector() = default;
    ~RecordedVector() = default;

    [[nodiscard]] const_reference at(SizeType index) const;
    [[nodiscard]] const_reference operator[](SizeType index) const;
    [[nodiscard]] const_reference front() const;
    [[nodiscard]] const_reference back() const;
    [[nodiscard]] T const* data() const;

    [[nodiscard]] const_iterator begin() const;
    [[nodiscard]] const_iterator end() const;
    [[nodiscard]] const_iterator cbegin() const;
    [[nodiscard]] const_iterator cend() const;
    [[nodiscard]] const_reverse_iterator rbegin() const;
    [[nodiscard]] const_reverse_iterator rend() const;
    [[nodiscard]] const_reverse_iterator crbegin() const;
    [[nodiscard]] const_reverse_iterator crend() const;

    [[nodiscard]] SizeType size() const;
    [[nodiscard]] bool empty() const;

    void reserve(SizeType n);

    void clear();
    iterator insert(const_iterator pos, T const& value);
    iterator insert(const_iterator pos, T&& value);
    template<class... TArgs>
    iterator emplace(const_iterator pos, TArgs&&... value);
    template<class TArg>
    void push_back(TArg&& arg);
    template<class... TArgs>
    reference emplace_back(TArgs&&... arg);
    const_iterator erase(const_iterator pos);
    void pop_back();

    [[nodiscard]] reference modify(SizeType index);
    [[nodiscard]] reference modify(const_iterator pos);

    void clearEvents();
    [[nodiscard]] SizeType eventsSize() const;
    [[nodiscard]] EventQueue const& getEventQueue() const;
    [[nodiscard]] bool isRegisteringEvents() const;
    void registerEvents(bool enable);

private:
    void pushEvent(RecordedEvent event);

    std::vector<T> g_container;
    EventQueue g_events;
#ifdef FGE_DEF_SERVER
    bool g_registerEvents{true};
#else
    bool g_registerEvents{false};
#endif

    friend Packet& operator<< <T>(Packet& pck, RecordedVector const& vec);
    friend Packet const& operator>> <T>(Packet const& pck, RecordedVector& vec);
};

/**
 * \class NetworkTypeVector
 * \ingroup network
 * \brief The network type for a vector
 */
template<class T>
class NetworkTypeVector : public NetworkTypeBase
{
public:
    NetworkTypeVector(RecordedVector<T>* source);
    ~NetworkTypeVector() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    void forceCheckClient(Identity const& id) override;
    void forceUncheckClient(Identity const& id) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

private:
    void createClientData(std::shared_ptr<void>& ptr) const override;
    void applyClientData(std::shared_ptr<void>& ptr) const override;

    struct DataDeleter
    {
        inline void operator()(void* ptr) const { delete static_cast<typename RecordedVector<T>::EventQueue*>(ptr); }
    };

    enum class PackTypes : uint8_t
    {
        FULL,
        PARTIAL
    };

    RecordedVector<T>* g_typeSource;
};

/**
 * \class NetworkTypeEvents
 * \ingroup network
 * \brief The network type for an event queue
 */
template<class TEnum, class TData = void>
class NetworkTypeEvents : public NetworkTypeBase
{
public:
    using Event = std::conditional_t<std::is_void_v<TData>, TEnum, std::pair<TEnum, TData>>;

    NetworkTypeEvents() = default;
    ~NetworkTypeEvents() override = default;

    void const* getSource() const override;

    bool applyData(Packet const& pck) override;
    void packData(Packet& pck, Identity const& id) override;
    void packData(Packet& pck) override;

    void forceCheckClient(Identity const& id) override;
    void forceUncheckClient(Identity const& id) override;

    bool check() const override;
    void forceCheck() override;
    void forceUncheck() override;

    void pushEvent(Event const& event);
    void pushEventIgnore(Event const& event, Identity const& ignoreId);

    fge::CallbackHandler<Event> _onEvent; ///< Callback called when an event is received

private:
    void createClientData(std::shared_ptr<void>& ptr) const override;
    void applyClientData(std::shared_ptr<void>& ptr) const override;

    using EventQueue = std::deque<Event>;

    struct DataDeleter
    {
        inline void operator()(void* ptr) const { delete static_cast<EventQueue*>(ptr); }
    };

    bool g_modified{false}; ///< Flag to know if a new event has been added
};

/**
 * \class NetworkTypeHandler
 * \ingroup network
 * \brief A regroupment of network types
 *
 * In order to synchronize a certain number of variables with the network, you can use a NetworkTypeHandler.
 * It will regroup all the network types and provide a way to update them all at once.
 */
class FGE_API NetworkTypeHandler
{
public:
    NetworkTypeHandler() = default;
    ~NetworkTypeHandler() = default;

    //Copy function that does nothing
    NetworkTypeHandler([[maybe_unused]] NetworkTypeHandler const& n) {}
    NetworkTypeHandler& operator=([[maybe_unused]] NetworkTypeHandler const& n) { return *this; }

    void clear();

    void clientsCheckup(ClientList const& clients, bool force = false) const;
    void forceCheckClient(Identity const& id) const;
    void forceUncheckClient(Identity const& id) const;

    /**
     * \brief Update all network types that need it
     *
     * This does nothing if there is no updatable network type inside the container.
     *
     * \see NetworkTypeBase::update
     * \param deltaTime The time since the last update
     */
    inline void update(fge::DeltaTime const& deltaTime) const
    {
        if (this->g_haveUpdatable)
        {
            this->updateAll(deltaTime);
        }
    }
    /**
     * \brief Call NetworkTypeBase::resync() on all network types
     */
    void resync() const;

    NetworkTypeBase* push(std::unique_ptr<NetworkTypeBase>&& newNet);
    template<class T, class... TArgs>
    T* push(TArgs&&... args)
    {
        static_assert(std::is_base_of_v<NetworkTypeBase, T>, "T must inherit from NetworkTypeBase");
        return static_cast<T*>(this->push(std::make_unique<T>(std::forward<TArgs>(args)...)));
    }
    template<class T, class... TArgs>
    NetworkType<T>* pushTrivial(TArgs&&... args)
    {
        return static_cast<NetworkType<T>*>(
                this->push(std::make_unique<NetworkType<T>>(fge::DataAccessor<T>{std::forward<TArgs>(args)...})));
    }

    std::size_t packNeededUpdate(Packet& pck) const;
    void unpackNeededUpdate(Packet const& pck, Identity const& id) const;

    [[nodiscard]] inline std::size_t size() const { return this->g_data.size(); }
    [[nodiscard]] inline NetworkTypeBase* get(std::size_t index) const { return this->g_data[index].get(); }
    template<class T>
    [[nodiscard]] inline T* get(std::size_t index) const
    {
        static_assert(std::is_base_of_v<NetworkTypeBase, T>, "T must inherit from NetworkTypeBase");
        return static_cast<T*>(this->g_data[index].get());
    }
    [[nodiscard]] inline NetworkTypeBase* operator[](std::size_t index) const { return this->g_data[index].get(); }

    void ignoreClient(Identity const& id);
    void unignoreClient(Identity const& id);
    [[nodiscard]] bool isIgnored(Identity const& id) const;
    void clearIgnoredClients();

private:
    void updateAll(fge::DeltaTime const& deltaTime) const;

    bool g_haveUpdatable{false}; ///< \b true if at least one network type is updatable
    std::vector<std::unique_ptr<NetworkTypeBase>> g_data;
    std::unordered_set<Identity, IdentityHash> g_ignoredClients; ///< Set of clients that are ignored for the update
};

} // namespace net
} // namespace fge

#include "C_networkType.inl"

#endif // _FGE_C_NETWORKTYPE_HPP_INCLUDED
