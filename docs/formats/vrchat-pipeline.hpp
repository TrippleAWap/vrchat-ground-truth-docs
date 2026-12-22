// Format:  VRChat "pipeline" WebSocket: the realtime event channel of the VRChat web API
//          (friend presence, notifications, groups, instance queue, content refresh). Server ->
//          client JSON text frames, each {"type", "content"} with `content` a second JSON document
//          serialized into a string (double-encoded). One struct per message type's decoded content.
// Covers:  the channel as documented by vrchatapi/specification @ 6542f51e (OpenAPI 1.22.0,
//          schemas/Websocket*.yaml), vrchat.community websocket.mdx @ 9f7fe20b, VRCX @ e819c4e4
//          (src/services/websocket.js), vrchatapi-javascript src/websocket.ts and the vrchatapi-csharp
//          realtime wrapper @ 04e682bc. No frame of the retail client has been captured (see
//          Sources). Out of scope: the REST objects embedded in messages (User, Notification,
//          NotificationV2, GroupLimitedMember, GroupRole: REST API headers, kept here as raw JSON
//          text), the auth cookie itself, the WebSocket (RFC 6455) layer.
// Order:   WebSocket text frames, UTF-8 JSON. Members hold decoded JSON values; each comment
//          starts with the JSON key in quotes. "raw JSON" = the value kept as its JSON text.
//          Keys absent in a message are std::optional; the spec marks most content fields
//          optional, so only keys the notes call required are plain members.
// Sources: docs/protocol/vrchat-api.md §1 (URL), §5 (pipeline), §7 (gaps);
//          docs/protocol/vrchat-mitm-2026-12-06.md ("Open: pipeline WebSocket NOT captured");
//          docs/protocol/client-behavior.md §1.2, §3, §6.
// History: 2026-12-21 created from the notes above.
//
// Connect:   wss://pipeline.vrchat.cloud/?authToken=<auth cookie value, authcookie_...>
//            The C# wrapper builds <EndpointURL minus trailing '/'>/?authToken=<token>; the JS SDK sets
//            searchParams "authToken". VRCX instead uses ?auth=<token> with the token from GET /auth
//            ("token"); [uncertain] both names accepted. A proper User-Agent is required. The token must
//            be used from the IP that obtained it, else the server closes with an error frame.
//            Multiple concurrent connections all receive the same messages.
// Transport: the retail client uses a separate TLS stack (WebSocketSharp / Mono System.Net.WebSockets,
//            not BestHTTP); the server is on AWS (2600:9000:..., several persistent connections), not
//            Cloudflare. mitmproxy local mode did not intercept it (vrchat-mitm-2026-12-06.md).
// Direction: receive-only per websocket.mdx ("sending is undefined behaviour"). [uncertain] the official
//            C# wrapper sends PipelineHeartbeat every 30 s (first after 30 s); VRCX and the JS SDK send
//            nothing. Whether the server reads it, and the key casing it expects, is TODO.
// Reconnect: VRCX waits 5 s after close; close codes 1000 / 1001 are graceful; after an unexpected close
//            it refetches notifications and friends. /config websocketQuickReconnectTime (default 2) and
//            websocketReconnectMaxDelay (2): units TODO. VRCX drops a frame identical to the previous one
//            (the server sometimes sends duplicates [uncertain]). When the retail client connects relative
//            to Photon: TODO (client-behavior.md §1.2).
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace vrc_pipeline {

// ---------------------------------------------------------------------------------------
// Message types
// ---------------------------------------------------------------------------------------

// Frame "type" values. All S->C, sent when the named change happens on the server.
// Discriminator list: spec schemas/WebsocketMessage.yaml (29 types); the last two only in VRCX.
// No numeric values on the wire: the wire form is the string in kPipelineTypeNames.
// docs/protocol/vrchat-api.md §5.3
enum class PipelineMessageType : std::uint8_t {
    FriendOnline,          // "friend-online": a friend came online; PipelineFriendOnline
    FriendActive,          // "friend-active": a friend is active on the website; PipelineFriendActive
    FriendOffline,         // "friend-offline"; PipelineFriendOffline
    FriendLocation,        // "friend-location": a friend changed instance; PipelineFriendLocation
    FriendUpdate,          // "friend-update": friend's profile changed; PipelineUserIdAndUser
    FriendAdd,             // "friend-add"; PipelineUserIdAndUser
    FriendDelete,          // "friend-delete"; PipelineUserIdOnly
    UserUpdate,            // "user-update": own user changed; PipelineUserUpdate
    UserLocation,          // "user-location": own location changed; PipelineUserLocation
    UserBadgeAssigned,     // "user-badge-assigned"; PipelineUserBadgeAssigned
    UserBadgeUnassigned,   // "user-badge-unassigned"; PipelineUserBadgeUnassigned
    Notification,          // "notification": a Notification object (raw JSON)
    ResponseNotification,  // "response-notification"; PipelineResponseNotification
    SeeNotification,       // "see-notification": content is a bare not_... id, NOT JSON
    HideNotification,      // "hide-notification": content is a bare not_... id, NOT JSON
    ClearNotification,     // "clear-notification": no content
    NotificationV2,        // "notification-v2": NotificationV2 object; PipelineNotificationV2
    NotificationV2Update,  // "notification-v2-update"; PipelineNotificationV2Update
    NotificationV2Delete,  // "notification-v2-delete"; PipelineNotificationV2Delete
    GroupJoined,           // "group-joined"; PipelineGroupId
    GroupLeft,             // "group-left"; PipelineGroupId
    GroupMemberUpdated,    // "group-member-updated"; PipelineGroupMemberUpdated
    GroupRoleUpdated,      // "group-role-updated"; PipelineGroupRoleUpdated
    InstanceQueueJoined,   // "instance-queue-joined"; PipelineInstanceQueueJoined
    InstanceQueueReady,    // "instance-queue-ready"; PipelineInstanceQueueReady
    InstanceClosed,        // "instance-closed"; PipelineInstanceClosed
    ContentRefresh,        // "content-refresh"; PipelineContentRefresh
    ModifiedImageUpdate,   // "modified-image-update"; PipelineModifiedImageUpdate
    EconomyUpdate,         // "economy-update"; PipelineEconomyUpdate
    InstanceQueuePosition, // "instance-queue-position": VRCX only, not in the spec; PipelineInstanceQueuePosition
    InstanceQueueLeft,     // "instance-queue-left": VRCX only, not in the spec; PipelineInstanceQueueLeft
};

// Wire strings, indexed by PipelineMessageType.
inline constexpr std::array<std::string_view, 31> kPipelineTypeNames{{
    "friend-online", "friend-active", "friend-offline", "friend-location", "friend-update",
    "friend-add", "friend-delete", "user-update", "user-location", "user-badge-assigned",
    "user-badge-unassigned", "notification", "response-notification", "see-notification",
    "hide-notification", "clear-notification", "notification-v2", "notification-v2-update",
    "notification-v2-delete", "group-joined", "group-left", "group-member-updated",
    "group-role-updated", "instance-queue-joined", "instance-queue-ready", "instance-closed",
    "content-refresh", "modified-image-update", "economy-update", "instance-queue-position",
    "instance-queue-left",
}};

// "platform" values. websocket.mdx: "", standalonewindows, android, web, others possible.
// docs/protocol/vrchat-api.md §5.3
enum class PipelinePlatform : std::uint8_t {
    None,              // ""  (offline)
    StandaloneWindows, // "standalonewindows"
    Android,           // "android"
    Web,               // "web" (friend-active)
    Ios,               // "ios": [uncertain] example of "others possible"
};

// content-refresh "contentType". docs/protocol/vrchat-api.md §5.3
enum class PipelineContentType : std::uint8_t {
    Gallery, Icon, Emoji, Print, Prints, Sticker, Inventory, Avatar, World, // "gallery" ... "world", lowercase
};

// content-refresh "actionType". docs/protocol/vrchat-api.md §5.3
enum class PipelineContentAction : std::uint8_t {
    Created, Deleted, Add, Delete, // "created", "deleted", "add", "delete"
};

// ---------------------------------------------------------------------------------------
// Frames
// ---------------------------------------------------------------------------------------

// Every server text frame that is not an error. docs/protocol/vrchat-api.md §5.2
struct PipelineFrame {
    std::string                type;    // "type": one of kPipelineTypeNames
    std::optional<std::string> content; // "content": a STRING holding JSON; parse it a second time into the struct the
                                        //   type names. Exceptions: see-/hide-notification (bare not_... id, not JSON),
                                        //   clear-notification (absent). Robust decode (VRCX): if parsing fails keep the raw string
};

// Error frame, instead of PipelineFrame. docs/protocol/vrchat-api.md §5.2 (spec WebsocketMessageError.yaml)
// e.g. {"err":"authToken doesn't correspond with an active session","authToken":"{authToken}","ip":"{ipAddress}"},
//      {"err":"Error finding user {userId}"}
struct PipelineErrorFrame {
    std::string                                      err;   // "err": message text
    std::vector<std::pair<std::string, std::string>> extra; // any other keys ("authToken", "ip", ...), raw JSON values
};

using PipelineServerFrame = std::variant<PipelineFrame, PipelineErrorFrame>; // tag: key "err" present -> PipelineErrorFrame

// C->S, [uncertain]: sent only by the vrchatapi-csharp realtime wrapper, every 30 s. Serialized with
// System.Text.Json defaults (no naming policy), so the keys are likely PascalCase as below [uncertain].
// docs/protocol/vrchat-api.md §5.1 (VRChatRealtimeClient.cs SetupHeartbeatTimer, HeartbeatMessage.cs)
struct PipelineHeartbeat {
    std::string  Type;      // "Type": "heartbeat"
    std::uint8_t Connected; // "Connected": true
    std::string  Nonce;     // "Nonce": new GUID string per frame
};

// ---------------------------------------------------------------------------------------
// Content shapes (after the second parse). Field lists from the spec and websocket.mdx.
// docs/protocol/vrchat-api.md §5.3
// ---------------------------------------------------------------------------------------

// friend-online
struct PipelineFriendOnline {
    std::string                userId;            // "userId": usr_...
    std::string                platform;          // "platform": PipelinePlatform
    std::string                location;          // "location": location string; world part empty on orange / red
                                                  //   status or in private worlds
    std::optional<std::uint8_t> canRequestInvite; // "canRequestInvite": bool
    std::optional<std::string> user;              // "user": User object, raw JSON. VRCX deletes user.state before use
};

// friend-active. The key is "userid" (lowercase) in websocket.mdx but "userId" in spec
// WebsocketFriendActive.yaml (all three fields required there): accept both.
struct PipelineFriendActive {
    std::string userId;   // "userId" or "userid"
    std::string platform; // "platform": "web"
    std::string user;     // "user": User object, raw JSON
};

// friend-offline. Example frame (constructed in vrchat-api.md §5.2 from the documented shape, zero UUID):
// {"type":"friend-offline","content":"{\"userId\":\"usr_00000000-0000-0000-0000-000000000000\",\"platform\":\"\"}"}
struct PipelineFriendOffline {
    std::string userId;   // "userId"
    std::string platform; // "platform": "" (offline)
};

// friend-location. All keys required in the spec.
struct PipelineFriendLocation {
    std::string  userId;              // "userId"
    std::string  location;            // "location"
    std::string  travelingToLocation; // "travelingToLocation"
    std::string  worldId;             // "worldId": wrld_..., or "private" when hidden
    std::uint8_t canRequestInvite;    // "canRequestInvite": bool
    std::string  user;                // "user": User object, raw JSON
};

// friend-update, friend-add
struct PipelineUserIdAndUser {
    std::string userId; // "userId"
    std::string user;   // "user": User object, raw JSON
};

// friend-delete
struct PipelineUserIdOnly {
    std::string userId; // "userId"
};

// user-update: own user, a reduced object.
struct PipelineUserUpdate {
    std::string userId; // "userId"
    std::string user;   // "user": raw JSON with keys bio, currentAvatar, currentAvatarImageUrl,
                        //   currentAvatarThumbnailImageUrl, displayName, fallbackAvatar, id, profilePicOverride,
                        //   status, statusDescription, tags, userIcon, username
};

// user-location
struct PipelineUserLocation {
    std::string userId;              // "userId"
    std::string user;                // "user": raw JSON
    std::string location;            // "location"
    std::string instance;            // "instance": location without the worldId
    std::string travelingToLocation; // "travelingToLocation"
};

// user-badge-assigned
struct PipelineUserBadgeAssigned {
    std::string badge;   // "badge": badge object, raw JSON
};

// user-badge-unassigned
struct PipelineUserBadgeUnassigned {
    std::string badgeId; // "badgeId"
};

// response-notification
struct PipelineResponseNotification {
    std::string notificationId; // "notificationId"
    std::string receiverId;     // "receiverId"
    std::string responseId;     // "responseId"
};

// notification: the Notification object; key subset named in the notes. Detail schemas (spec
// WebsocketNotificationDetail*): invite, inviteResponse, requestInvite, requestInviteResponse, boop, voteToKick.
struct PipelineNotification {
    std::string id;           // "id": not_...
    std::string type;         // "type"
    std::string senderUserId; // "senderUserId"
    std::string details;      // "details": raw JSON, shape per type
    std::string raw;          // the whole content, raw JSON (other keys: REST Notification schema)
};

// notification-v2: NotificationV2 object; key subset named in the notes, the rest in `raw`.
struct PipelineNotificationV2 {
    std::string   id;              // "id"
    std::uint32_t version;         // "version": 2
    std::string   type;            // "type"
    std::string   category;        // "category"
    std::uint8_t  isSystem;        // "isSystem": bool
    std::uint8_t  ignoreDND;       // "ignoreDND": bool
    std::string   senderUserId;    // "senderUserId"
    std::string   receiverUserId;  // "receiverUserId"
    std::string   title;           // "title"
    std::string   message;         // "message"
    std::string   link;            // "link"
    std::string   responses;       // "responses": array, raw JSON
    std::string   expiresAt;       // "expiresAt": date-time
    std::string   expiryAfterSeen; // "expiryAfterSeen": raw JSON (type TODO)
    std::uint8_t  requireSeen;     // "requireSeen": bool
    std::uint8_t  seen;            // "seen": bool
    std::uint8_t  canDelete;       // "canDelete": bool
    std::string   createdAt;       // "createdAt": date-time
    std::string   updatedAt;       // "updatedAt": date-time
    std::string   raw;             // the whole content, raw JSON
};

// notification-v2-update
struct PipelineNotificationV2Update {
    std::string   id;      // "id"
    std::uint32_t version; // "version"
    std::string   updates; // "updates": object of changed keys, raw JSON
};

// notification-v2-delete
struct PipelineNotificationV2Delete {
    std::vector<std::string> ids;     // "ids"
    std::uint32_t            version; // "version"
};

// group-joined, group-left
struct PipelineGroupId {
    std::string groupId; // "groupId": grp_...
};

// group-member-updated
struct PipelineGroupMemberUpdated {
    std::string member; // "member": GroupLimitedMember, raw JSON
};

// group-role-updated
struct PipelineGroupRoleUpdated {
    std::string role;   // "role": GroupRole, raw JSON
};

// instance-queue-joined
struct PipelineInstanceQueueJoined {
    std::string  instanceLocation; // "instanceLocation"
    std::int32_t position;         // "position": [uncertain] width; place in the queue
};

// instance-queue-ready
struct PipelineInstanceQueueReady {
    std::string instanceLocation; // "instanceLocation"
    std::string expiry;           // "expiry": date-time
};

// instance-closed. VRCX notes worldName / groupName / hardClose as TODO.
struct PipelineInstanceClosed {
    std::string instanceLocation; // "instanceLocation": required
};

// content-refresh
struct PipelineContentRefresh {
    std::string                contentType; // "contentType": PipelineContentType
    std::optional<std::string> fileId;      // "fileId"
    std::optional<std::string> itemId;      // "itemId"
    std::optional<std::string> itemType;    // "itemType"
    std::optional<std::string> actionType;  // "actionType": PipelineContentAction
};

// modified-image-update
struct PipelineModifiedImageUpdate {
    std::string   fileId;          // "fileId"
    std::uint32_t pixelSize;       // "pixelSize": [uncertain] width
    std::uint32_t versionNumber;   // "versionNumber": [uncertain] width
    std::uint8_t  needsProcessing; // "needsProcessing": bool
};

// economy-update. [uncertain] the docs say "dirtyPurchases", VRCX reads "walletBalance"; types TODO.
struct PipelineEconomyUpdate {
    std::optional<std::string> dirtyPurchases; // "dirtyPurchases": raw JSON
    std::optional<std::string> walletBalance;  // "walletBalance": raw JSON
};

// instance-queue-position (VRCX only)
struct PipelineInstanceQueuePosition {
    std::string  instanceLocation; // "instanceLocation"
    std::int32_t position;         // "position": [uncertain] width
    std::int32_t queueSize;        // "queueSize": [uncertain] width
};

// instance-queue-left (VRCX only)
struct PipelineInstanceQueueLeft {
    std::string instanceLocation; // "instanceLocation"
};

} // namespace vrc_pipeline
