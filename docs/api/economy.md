# Economy

Economy Docs Here

All paths are relative to the base URL `https://api.vrchat.cloud/api/1`. Source: community spec v1.24.0 unless marked ✅ capture-confirmed.

### <span class="http-method http-get">GET</span> `/auth/user/subscription` { #op-get-auth-user-subscription }

**Get Current Subscriptions**  
`operationId: getCurrentSubscriptions` · auth: auth cookie

Get a list of all current user subscriptions.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserSubscription`](schemas/s-u.md#schema-usersubscription)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/licenses/active` { #op-get-economy-licenses-active }

**Get Active Licenses**  
`operationId: getActiveLicenses` · auth: auth cookie

Gets active licenses

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`License`](schemas/j-l.md#schema-license)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/metrics/earnings` { #op-get-economy-metrics-earnings }

**Get Earnings Metrics**  
`operationId: getEarningsMetrics` · auth: auth cookie

Gets earnings totals and breakdown metrics for the currently authenticated user.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `metricDateStart` | string |  | Lower bound for economy metrics queries. Observed formats include both date-only and full ISO timestamps. |
| `metricDateEnd` | string |  | Upper bound for economy metrics queries. Observed formats include both date-only and full ISO timestamps. |
| `sellerId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Filter results by seller. |
| `groupByDuration` | string |  | Time bucket size for economy metrics. Observed values include `days` and `years`. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`EarningsMetrics`](schemas/d-f.md#schema-earningsmetrics) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/economy/purchase/listing` { #op-post-economy-purchase-listing }

**Purchase Product Listing**  
`operationId: purchaseProductListing` · auth: auth cookie

Purchases a product listing

*Request body* (`application/json`) — [`PurchaseProductListingRequest`](schemas/p-r.md#schema-purchaseproductlistingrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contextData` | object |  |  |
| `listingId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ |  |
| `listingVariantId` | [`ProductListingVariantID`](schemas/p-r.md#schema-productlistingvariantid) |  |  |
| `quantity` | integer | ✓ | default `1` |
| `receiverId` | [`UserID`](schemas/s-u.md#schema-userid) |  |  |
| `stackable` | boolean |  |  |
| `totalPrice` | integer | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductPurchase`](schemas/p-r.md#schema-productpurchase) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/purchases` { #op-get-economy-purchases }

**Get Product Purchases**  
`operationId: getProductPurchases` · auth: auth cookie

Gets product purchases

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean |  | Filter for users' listings and inventory bundles. |
| `buyerId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Must be a valid user ID. |
| `receiverId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Must be a valid user ID. |
| `sellerId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Filter results by seller. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `mostRecent` | boolean |  |  |
| `sort` | [`SortOptionProductPurchase`](schemas/s-u.md#schema-sortoptionproductpurchase) |  | The sort order of the results. |
| `order` | [`OrderOptionShort`](schemas/m-o.md#schema-orderoptionshort) |  | Result ordering |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductPurchase`](schemas/p-r.md#schema-productpurchase)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/purchases/{productPurchaseId}` { #op-get-economy-purchases-productpurchaseid }

**Get Product Purchase**  
`operationId: getProductPurchase` · auth: auth cookie

Gets a single product purchase

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productPurchaseId` | [`ProductPurchaseID`](schemas/p-r.md#schema-productpurchaseid) | ✓ | Must be a valid purchase ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductPurchase`](schemas/p-r.md#schema-productpurchase) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/purchases/{productPurchaseId}/stacks` { #op-get-economy-purchases-productpurchaseid-stacks }

**Get Product Purchase Stacks**  
`operationId: getProductPurchaseStacks` · auth: auth cookie

Gets stacks for a product purchase

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productPurchaseId` | [`ProductPurchaseID`](schemas/p-r.md#schema-productpurchaseid) | ✓ | Must be a valid purchase ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` | Returns a list of stacks for a product purchase. | [`Unknown`](schemas/s-u.md#schema-unknown)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/status` { #op-get-economy-status }

**Get Economy Status**  
`operationId: getEconomyStatus` · auth: auth cookie

Get whether the economy is accepting requests.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`EconomyStatus`](schemas/d-f.md#schema-economystatus) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/store` { #op-get-economy-store }

**Get Store**  
`operationId: getStore` · auth: auth cookie

Gets a store

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `storeId` | [`StoreID`](schemas/s-u.md#schema-storeid) | ✓ |  |
| `hydrateContext` | boolean |  |  |
| `hydrateListings` | boolean |  | Listings fields will be populated. |
| `hydrateProducts` | boolean |  | Products fields will be populated. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Store`](schemas/s-u.md#schema-store) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/store/shelves` { #op-get-economy-store-shelves }

**Get Store Shelves**  
`operationId: getStoreShelves` · auth: auth cookie

Gets the shelves for a store

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `storeId` | [`StoreID`](schemas/s-u.md#schema-storeid) | ✓ |  |
| `hydrateListings` | boolean |  | Listings fields will be populated. |
| `fetch` | [`StoreView`](schemas/s-u.md#schema-storeview) |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`StoreShelf`](schemas/s-u.md#schema-storeshelf)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/stores` { #op-get-economy-stores }

**List Stores**  
`operationId: listStores` · auth: auth cookie

List a seller's stores, adjusted for management views.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `sellerId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Seller to scope the results to. |
| `managementPov` | boolean |  | Return stores from the seller management point of view. |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Store`](schemas/s-u.md#schema-store)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when the seller's stores are unavailable to the caller. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/economy/subscriptions` { #op-get-economy-subscriptions }

**List Economy Subscriptions**  
`operationId: getEconomySubscriptions` · auth: auth cookie

List a subscriber's economy subscriptions.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `subscriberId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ |  |
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Unknown`](schemas/s-u.md#schema-unknown)[] |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when requesting another user's economy subscriptions. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/licenseGroups/{licenseGroupId}` { #op-get-licensegroups-licensegroupid }

**Get License Group**  
`operationId: getLicenseGroup` · auth: auth cookie

Get a single License Group by given ID.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `licenseGroupId` | [`LicenseGroupID`](schemas/j-l.md#schema-licensegroupid) | ✓ | Must be a valid license group ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`LicenseGroup`](schemas/j-l.md#schema-licensegroup) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/listing` { #op-post-listing }

**Create Product Listing**  
`operationId: createProductListingDirect` · auth: auth cookie

Creates a listing and returns the new ProductListing object. The request body is based on observed fields and may be incomplete.

*Request body* (`application/json`) (required) — [`CreateListingRequest`](schemas/a-c.md#schema-createlistingrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean |  |  |
| `description` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ |  |
| `listingType` | [`ProductListingType`](schemas/p-r.md#schema-productlistingtype) | ✓ |  |
| `priceTokens` | integer | ✓ |  |
| `productIds` | [`ProductID`](schemas/p-r.md#schema-productid)[] | ✓ |  |
| `storeIds` | [`StoreID`](schemas/s-u.md#schema-storeid)[] | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductListing`](schemas/p-r.md#schema-productlisting) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/listing/{productId}` { #op-delete-listing-productid }

**Delete Product Listing**  
`operationId: deleteProductListingDirect` · auth: auth cookie

Deletes a listing.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ | Must be a valid product ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `hydrate` | boolean |  | Populates some fields and changes types of others for certain objects. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`SuccessFlag`](schemas/s-u.md#schema-successflag) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/listing/{productId}` { #op-get-listing-productid }

**Get Product Listing**  
`operationId: getProductListing` · auth: auth cookie

Gets a product listing

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ | Must be a valid product ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `hydrate` | boolean |  | Populates some fields and changes types of others for certain objects. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductListing`](schemas/p-r.md#schema-productlisting) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/listing/{productId}` { #op-put-listing-productid }

**Update Product Listing**  
`operationId: updateProductListingDirect` · auth: auth cookie

Updates the active state of a listing. Setting `active` to `true` publishes the listing, while `false` unpublishes it.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ | Must be a valid product ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `hydrate` | boolean |  | Populates some fields and changes types of others for certain objects. |

*Request body* (`application/json`) (required) — [`UpdateListingRequest`](schemas/s-u.md#schema-updatelistingrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductListing`](schemas/p-r.md#schema-productlisting) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/listing/{productId}/products` { #op-get-listing-productid-products }

**Get Product Listing Products**  
`operationId: getProductListingProducts` · auth: auth cookie

List the products a listing sells.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ | Must be a valid product ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Product`](schemas/p-r.md#schema-product)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-post">POST</span> `/products` { #op-post-products }

**Create Product**  
`operationId: createProduct` · auth: auth cookie

Creates a product and returns the new Product object.

*Request body* (`application/json`) (required) — [`CreateProductRequest`](schemas/a-c.md#schema-createproductrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) | ✓ |  |
| `productType` | [`CreateProductRequestType`](schemas/a-c.md#schema-createproductrequesttype) | ✓ |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] | ✓ |  |
| `useForSubscriberList` | boolean | ✓ |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Product`](schemas/p-r.md#schema-product) |
| `400` | The request failed validation. VRChat validates the request before it looks up the resource, so this response is returned even when the ID in the path does not exist. The message names the offending field or parameter. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-delete">DELETE</span> `/products/{productId}` { #op-delete-products-productid }

**Delete Product**  
`operationId: deleteProduct` · auth: auth cookie

Deletes a product.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ | Must be a valid product ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`SuccessFlag`](schemas/s-u.md#schema-successflag) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/products/{productId}` { #op-get-products-productid }

**Get Product Listing (alternate)**  
`operationId: getProductListingAlternate` · auth: auth cookie · **DEPRECATED**

Gets a product listing

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ | Must be a valid product ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductListing`](schemas/p-r.md#schema-productlisting) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-put">PUT</span> `/products/{productId}` { #op-put-products-productid }

**Update Product**  
`operationId: updateProduct` · auth: auth cookie

Updates a product and returns the updated Product object.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `productId` | [`ProductID`](schemas/p-r.md#schema-productid) | ✓ | Must be a valid product ID. |

*Request body* (`application/json`) (required) — [`UpdateProductRequest`](schemas/s-u.md#schema-updateproductrequest)

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `displayName` | string |  |  |
| `imageId` | [`FileID`](schemas/d-f.md#schema-fileid) |  |  |
| `tags` | [`Tag`](schemas/s-u.md#schema-tag)[] |  |  |
| `useForSubscriberList` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Product`](schemas/p-r.md#schema-product) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/steam/transactions` { #op-get-steam-transactions }

**List Steam Transactions**  
`operationId: getSteamTransactions` · auth: auth cookie

Get all own Steam transactions.

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Transaction`](schemas/s-u.md#schema-transaction)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/steam/transactions/{transactionId}` { #op-get-steam-transactions-transactionid }

**Get Steam Transaction**  
`operationId: getSteamTransaction` · auth: auth cookie

Get a single Steam transactions by ID. This returns the exact same information as `getSteamTransactions`, so no point in using this endpoint.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `transactionId` | string | ✓ | Must be a valid transaction ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Transaction`](schemas/s-u.md#schema-transaction) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/subscriptions` { #op-get-subscriptions }

**List Subscriptions**  
`operationId: getSubscriptions` · auth: auth cookie

List all existing Subscriptions. For example, "vrchatplus-monthly" and "vrchatplus-yearly".

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `gifts` | boolean |  | Return giftable subscriptions instead of standard ones. |
| `recurring` | boolean |  | Return recurring subscriptions instead of standard ones. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Subscription`](schemas/s-u.md#schema-subscription)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/tokenBundles` { #op-get-tokenbundles }

**List Token Bundles**  
`operationId: getTokenBundles` · auth: auth cookie

Gets the list of token bundles

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`TokenBundle`](schemas/s-u.md#schema-tokenbundle)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/bulk/gift/purchases` { #op-get-user-bulk-gift-purchases }

**Get Bulk Gift Purchases**  
`operationId: getBulkGiftPurchases` · auth: auth cookie

Get bulk gift purchases made by the user.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `mostRecent` | boolean |  |  |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Unknown`](schemas/s-u.md#schema-unknown)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/subscription/recent` { #op-get-user-subscription-recent }

**Get Recent Subscription**  
`operationId: getRecentSubscription` · auth: auth cookie

Get the most recent user subscription.

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Filter by UserID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserSubscription`](schemas/s-u.md#schema-usersubscription) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/balance` { #op-get-user-userid-balance }

**Get Balance**  
`operationId: getBalance` · auth: auth cookie

Return the balance of a user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Balance`](schemas/a-c.md#schema-balance) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/economy/account` { #op-get-user-userid-economy-account }

**Get Economy Account**  
`operationId: getEconomyAccount` · auth: auth cookie

Gets the economy account of a user

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `getLimits` | boolean |  | Include the account's spending limits in the response. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`EconomyAccount`](schemas/d-f.md#schema-economyaccount) \| null |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/economy/balance` { #op-get-user-userid-economy-balance }

**Get Economy Balance**  
`operationId: getEconomyBalance` · auth: auth cookie

Return the balance of a user's economy account.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Balance`](schemas/a-c.md#schema-balance) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/economy/balances` { #op-get-user-userid-economy-balances }

**Get Economy Balances**  
`operationId: getEconomyBalances` · auth: auth cookie

Gets the combined balances for a user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`EconomyBalances`](schemas/d-f.md#schema-economybalances) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/economy/payouts/list` { #op-get-user-userid-economy-payouts-list }

**Get Economy Payouts**  
`operationId: getEconomyPayouts` · auth: auth cookie

Gets the payout history for a user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`EconomyPayoutList`](schemas/d-f.md#schema-economypayoutlist) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/economy/payouts/status` { #op-get-user-userid-economy-payouts-status }

**Get Economy Payout Status**  
`operationId: getEconomyPayoutStatus` · auth: auth cookie

Gets the current payout status and eligibility information for a user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`EconomyPayoutStatus`](schemas/d-f.md#schema-economypayoutstatus) |
| `400` | Error response when the account is not in a state that supports the request, such as an account never onboarded for payouts. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/economy/transactions` { #op-get-user-userid-economy-transactions }

**Get Product Purchase History**  
`operationId: getProductPurchaseHistory` · auth: auth cookie

Gets a history of product purchases

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `dateMin` | string (date-time) |  | The start date of the search range. |
| `dateMax` | string (date-time) |  | The end date of the search range. |
| `fromUserId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Must be a valid user ID. |
| `toUserId` | [`UserID`](schemas/s-u.md#schema-userid) |  | Must be a valid user ID. |
| `sort` | [`SortOptionProductPurchase`](schemas/s-u.md#schema-sortoptionproductpurchase) |  | The sort order of the results. |
| `order` | [`OrderOptionShort`](schemas/m-o.md#schema-orderoptionshort) |  | Result ordering |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductPurchaseHistory`](schemas/p-r.md#schema-productpurchasehistory) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/listings` { #op-get-user-userid-listings }

**Get User Product Listings**  
`operationId: getProductListings` · auth: auth cookie

Gets the product listings of a given user

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |
| `hydrate` | boolean |  | Populates some fields and changes types of others for certain objects. |
| `listingType` | string |  | Filter user listings by category. Observed values include `otp` and `subscription`. |
| `groupId` | [`GroupID`](schemas/g-i.md#schema-groupid) |  | Must be a valid group ID. |
| `active` | boolean |  | Filter for users' listings and inventory bundles. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`ProductListing`](schemas/p-r.md#schema-productlisting)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |
| `403` | Error response when requesting another user's product listings. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/products` { #op-get-user-userid-products }

**List User Products**  
`operationId: listUserProducts` · auth: auth cookie

Gets the products of a given user.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `n` | integer |  | The number of objects to return. — default `60` |
| `offset` | integer |  | A zero-based offset from the default object sorting from where search results start. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`Product`](schemas/p-r.md#schema-product)[] |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/user/{userId}/tilia/kyc` { #op-get-user-userid-tilia-kyc }

**Get User Tilia KYC**  
`operationId: getUserTiliaKyc` · auth: auth cookie

Gets KYC status details for a user's Tilia account.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`TiliaKyc`](schemas/s-u.md#schema-tiliakyc) |
| `400` | Error response when the account is not in a state that supports the request, such as an account never onboarded for payouts. | [`Error`](schemas/d-f.md#schema-error) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
### <span class="http-method http-get">GET</span> `/users/{userId}/subscription/eligible` { #op-get-users-userid-subscription-eligible }

**Get User Subscription Eligibility**  
`operationId: getUserSubscriptionEligible` · auth: auth cookie

Get the user's eligibility status for subscriptions.

*Path parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](schemas/s-u.md#schema-userid) | ✓ | Must be a valid user ID. |

*Query parameters*

| Name | Type | Req | Description |
|---|---|:--:|---|
| `steamId` | string |  | The Steam ID of the user. |

*Responses*

| Status | Description | Body |
|---|---|---|
| `200` |  | [`UserSubscriptionEligible`](schemas/s-u.md#schema-usersubscriptioneligible) |
| `401` | Error response due to missing auth cookie. | [`Error`](schemas/d-f.md#schema-error) |

---
