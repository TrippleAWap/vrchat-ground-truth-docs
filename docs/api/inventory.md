# Inventory

The inventory manages collectable items, such as drop bundles and their contents.

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/cosmetics/index/{itemType}` { #op-get-cosmetics-index-itemtype }

**List Cosmetics**  
`operationId: getCosmetics` · auth: auth cookie

List every cosmetic of a kind that VRChat has published, whether or not the caller owns it.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `itemType` | [`CosmeticItemType`](schemas/a-c.md#schema-cosmeticitemtype) | ✓ | The kind of cosmetic to list. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryTemplate`](schemas/g-i.md#schema-inventorytemplate)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory` { #op-get-inventory }

**Get Inventory**  
`operationId: getInventory` · auth: auth cookie

Returns an Inventory object.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `holderId` | [`UserID`](schemas/s-u.md#schema-userid) |  | The UserID of the owner of the inventory; defaults to the currently authenticated user. |
| `equipSlot` | [`InventoryEquipSlot`](schemas/g-i.md#schema-inventoryequipslot) |  | Filter for inventory retrieval. |
| `order` | [`InventorySortOrder`](schemas/g-i.md#schema-inventorysortorder) |  | Sort order for inventory retrieval. |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag) |  | Filter tags for inventory retrieval (comma-separated). |
| `types` | [`InventoryItemType`](schemas/g-i.md#schema-inventoryitemtype) |  | Filter for inventory retrieval. |
| `flags` | [`InventoryFlag`](schemas/g-i.md#schema-inventoryflag) |  | Filter flags for inventory retrieval (comma-separated). |
| `notTypes` | [`InventoryItemType`](schemas/g-i.md#schema-inventoryitemtype) |  | Filter out types for inventory retrieval (comma-separated). |
| `notFlags` | [`InventoryFlag`](schemas/g-i.md#schema-inventoryflag) |  | Filter out flags for inventory retrieval (comma-separated). |
| `archived` | boolean |  | Filter archived status for inventory retrieval. |
| `seen` | boolean |  |  |
| `isNavBar` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Inventory`](schemas/g-i.md#schema-inventory) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response due to missing permissions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/inventory/cloning/direct` { #op-post-inventory-cloning-direct }

**Share Inventory Item Direct**  
`operationId: shareInventoryItemDirect` · auth: auth cookie

Share content directly with other users.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `itemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Id for inventory item sharing. |
| `duration` | integer | ✓ | The duration before the sharing pedestal despawns. — default `90` |

*Request body* (`application/json`) (required) — [`ShareInventoryItemDirectRequest`](schemas/s-u.md#schema-shareinventoryitemdirectrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `itemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ |  |
| `users` | [`UserID`](schemas/s-u.md#schema-userid)[] | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`OkStatus`](schemas/m-o.md#schema-okstatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory/cloning/pedestal` { #op-get-inventory-cloning-pedestal }

**Share Inventory Item by Pedestal**  
`operationId: shareInventoryItemPedestal` · auth: auth cookie

Returns an InventorySpawn object.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `itemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Id for inventory item sharing. |
| `duration` | integer | ✓ | The duration before the sharing pedestal despawns. — default `90` |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventorySpawn`](schemas/g-i.md#schema-inventoryspawn) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory/collections` { #op-get-inventory-collections }

**List Inventory Collections**  
`operationId: getInventoryCollections` · auth: auth cookie

Returns a list of collection names.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | string[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory/drops` { #op-get-inventory-drops }

**List Inventory Drops**  
`operationId: getInventoryDrops` · auth: auth cookie

Returns a list of InventoryDrop objects.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean |  | Filter for users' listings and inventory bundles. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryDrop`](schemas/g-i.md#schema-inventorydrop)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory/global` { #op-get-inventory-global }

**Get Global Inventory**  
`operationId: getGlobalInventory` · auth: auth cookie

Returns the inventory items flagged `global`.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns the inventory items flagged `global`. | [`GlobalInventoryItem`](schemas/g-i.md#schema-globalinventoryitem)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory/spawn` { #op-get-inventory-spawn }

**Spawn Inventory Item**  
`operationId: spawnInventoryItem` · auth: auth cookie

Returns an InventorySpawn object.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `id` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Id for inventory item spawning. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventorySpawn`](schemas/g-i.md#schema-inventoryspawn) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory/template/{inventoryTemplateId}` { #op-get-inventory-template-inventorytemplateid }

**Get Inventory Template**  
`operationId: getInventoryTemplate` · auth: auth cookie

Returns an InventoryTemplate object.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `inventoryTemplateId` | [`InventoryTemplateID`](schemas/g-i.md#schema-inventorytemplateid) | ✓ | Must be a valid inventory template ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryTemplate`](schemas/g-i.md#schema-inventorytemplate) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/inventory/{inventoryItemId}` { #op-delete-inventory-inventoryitemid }

**Delete Own Inventory Item**  
`operationId: deleteOwnInventoryItem` · auth: auth cookie

Deletes an InventoryItem from the inventory of the currently logged in user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `inventoryItemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Must be a valid inventory item ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`SuccessFlag`](schemas/s-u.md#schema-successflag) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/inventory/{inventoryItemId}` { #op-get-inventory-inventoryitemid }

**Get Own Inventory Item**  
`operationId: getOwnInventoryItem` · auth: auth cookie

Returns an InventoryItem object held by the currently logged in user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `inventoryItemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Must be a valid inventory item ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryItem`](schemas/g-i.md#schema-inventoryitem) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/inventory/{inventoryItemId}` { #op-put-inventory-inventoryitemid }

**Update Own Inventory Item**  
`operationId: updateOwnInventoryItem` · auth: auth cookie

Returns the modified InventoryItem object as held by the currently logged in user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `inventoryItemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Must be a valid inventory item ID. |

*Request body* (`application/json`) — [`UpdateInventoryItemRequest`](schemas/s-u.md#schema-updateinventoryitemrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `isArchived` | boolean |  |  |
| `isSeen` | boolean |  |  |
| `userAttributes` | [`InventoryUserAttributes`](schemas/g-i.md#schema-inventoryuserattributes) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryItem`](schemas/g-i.md#schema-inventoryitem) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/inventory/{inventoryItemId}/consume` { #op-put-inventory-inventoryitemid-consume }

**Consume Own Inventory Item**  
`operationId: consumeOwnInventoryItem` · auth: auth cookie

Returns the modified InventoryItem object as held by the currently logged in user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `inventoryItemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Must be a valid inventory item ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryConsumptionResults`](schemas/g-i.md#schema-inventoryconsumptionresults) |
| `400` | Error response when trying to consume an InventoryItem lacking the consumable flag. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/inventory/{inventoryItemId}/equip` { #op-delete-inventory-inventoryitemid-equip }

**Unequip Own Inventory Slot**  
`operationId: unequipOwnInventorySlot` · auth: auth cookie

Unequips the InventoryItem in the given slot of the inventory of the currently logged in user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `inventoryItemId` | [`InventoryEquipSlot`](schemas/g-i.md#schema-inventoryequipslot) | ✓ | Selector for inventory slot management. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | string |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/inventory/{inventoryItemId}/equip` { #op-put-inventory-inventoryitemid-equip }

**Equip Own Inventory Item**  
`operationId: equipOwnInventoryItem` · auth: auth cookie

Returns the modified InventoryItem object as held by the currently logged in user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `inventoryItemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Must be a valid inventory item ID. |

*Request body* (`application/json`) — [`EquipInventoryItemRequest`](schemas/d-f.md#schema-equipinventoryitemrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `equipSlot` | [`InventoryEquipSlot`](schemas/g-i.md#schema-inventoryequipslot) | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryItem`](schemas/g-i.md#schema-inventoryitem) |
| `400` | Error response when trying to equip an InventoryItem lacking the equippable flag. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/reward/redeem` { #op-post-reward-redeem }

**Redeem Reward**  
`operationId: redeemReward` · auth: auth cookie

Redeem a reward for the currently logged in user.

*Request body* (`application/json`) (required) — [`RewardRedemptionRequest`](schemas/p-r.md#schema-rewardredemptionrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `code` | string | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`RewardRedemptionResult`](schemas/p-r.md#schema-rewardredemptionresult)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/cosmetics` { #op-get-user-userid-cosmetics }

**List User Cosmetics**  
`operationId: getUserCosmetics` · auth: auth cookie

List the cosmetics a user holds.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserCosmetic`](schemas/s-u.md#schema-usercosmetic)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/inventory/{inventoryItemId}` { #op-get-user-userid-inventory-inventoryitemid }

**Get User Inventory Item**  
`operationId: getUserInventoryItem` · auth: auth cookie

Returns an InventoryItem object held by the given user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |
| `inventoryItemId` | [`InventoryItemID`](schemas/g-i.md#schema-inventoryitemid) | ✓ | Must be a valid inventory item ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`InventoryItem`](schemas/g-i.md#schema-inventoryitem) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
