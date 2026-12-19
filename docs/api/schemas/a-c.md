# Schemas `A-C`

Object schemas from the community spec v1.24.0. `Unknown` is the spec's own marker for an unverified value.

#### `APIConfig` { #schema-apiconfig }

Global client configuration. The response carries decoy properties: plausible-looking names VRChat rerolls at random as deliberate obfuscation.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `CampaignStatus` | string | ✓ | The current platform-wide event taking place |
| `DisableBackgroundPreloads` | boolean | ✓ | Toggles if certain assets are preloaded in the background — default `True` |
| `LocationGiftingNonSubPrioEnabled` | boolean | ✓ | Toggles whether users without a current VRC+ subscription are priority recipients for gift drops — default `True` |
| `VoiceEnableDegradation` | boolean | ✓ | Unknown, probably voice optimization testing — default `False` |
| `VoiceEnableReceiverLimiting` | boolean | ✓ | Unknown, probably voice optimization testing — default `True` |
| `accessLogsUrls` | [`APIConfigAccessLogsURLs`](a-c.md#schema-apiconfigaccesslogsurls) | ✓ |  |
| `address` | string | ✓ | VRChat's office address |
| `ageVerificationInviteVisible` | boolean | ✓ |  |
| `ageVerificationP` | boolean | ✓ |  |
| `ageVerificationStatusVisible` | boolean | ✓ |  |
| `analysisMaxRetries` | integer | ✓ | Max retries for avatar analysis requests |
| `analysisRetryInterval` | integer | ✓ | Interval between retries for avatar analysis requests |
| `analyticsSegment_NewUI_PctOfUsers` | integer | ✓ | Unknown |
| `analyticsSegment_NewUI_Salt` | string | ✓ | Unknown |
| `announcements` | [`APIConfigAnnouncement`](a-c.md#schema-apiconfigannouncement)[] | ✓ | Public Announcements |
| `audioConfig` | [`APIConfigAudioConfig`](a-c.md#schema-apiconfigaudioconfig) |  |  |
| `availableLanguageCodes` | string[] | ✓ | List of supported Languages |
| `availableLanguages` | string[] | ✓ | List of supported Languages |
| `avatarPerfLimiter` | [`APIConfigAvatarPerfLimiter`](a-c.md#schema-apiconfigavatarperflimiter) | ✓ |  |
| `chatboxLogBufferSeconds` | integer | ✓ | Unknown — default `40` |
| `clientApiKey` | string | ✓ | apiKey to be used for all other requests |
| `clientBPSCeiling` | integer | ✓ | Unknown — default `18432` |
| `clientDisconnectTimeout` | integer | ✓ | Unknown — default `30000` |
| `clientMaxDatagrams` | integer |  |  |
| `clientNetDispatchThread` | boolean |  | Unknown — default `False` |
| `clientNetDispatchThreadMobile` | boolean | ✓ | Unknown — default `True` |
| `clientNetInThread` | boolean |  | Unknown — default `False` |
| `clientNetInThread2` | boolean |  | Unknown — default `False` |
| `clientNetInThreadMobile` | boolean |  | Unknown — default `False` |
| `clientNetInThreadMobile2` | boolean |  | Unknown — default `False` |
| `clientNetOutThread` | boolean |  | Unknown — default `False` |
| `clientNetOutThread2` | boolean |  | Unknown — default `False` |
| `clientNetOutThreadMobile` | boolean |  | Unknown — default `False` |
| `clientNetOutThreadMobile2` | boolean |  | Unknown — default `False` |
| `clientQR` | integer |  | Unknown — default `1` |
| `clientReservedPlayerBPS` | integer | ✓ | Unknown — default `7168` |
| `clientSentCountAllowance` | integer | ✓ | Unknown — default `15` |
| `clientUseAck2` | boolean |  |  |
| `constants` | [`APIConfigConstants`](a-c.md#schema-apiconfigconstants) | ✓ |  |
| `contactEmail` | string | ✓ | VRChat's contact email |
| `copyrightEmail` | string | ✓ | VRChat's copyright-issues-related email |
| `copyrightFormUrl` | string | ✓ | VRChat's DMCA claim webform url |
| `currentPrivacyVersion` | integer | ✓ | Current version number of the Privacy Agreement — default `1` |
| `currentTOSVersion` | integer | ✓ | Current version number of the Terms of Service |
| `defaultAvatar` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |
| `defaultStickerSet` | string | ✓ |  |
| `devLanguageCodes` | string[] |  | Unknown |
| `devSdkUrl` | string | ✓ | Link to download the development SDK, use downloadUrls instead — **deprecated** |
| `devSdkVersion` | string | ✓ | Version of the development SDK — **deprecated** |
| `dis-countdown` | string (date-time) | ✓ | Unknown, "dis" maybe for disconnect? |
| `disableAVProInProton` | boolean |  | Unknown — default `False` |
| `disableAvatarCopying` | boolean | ✓ | Toggles if copying avatars should be disabled — default `False` |
| `disableAvatarGating` | boolean | ✓ | Toggles if avatar gating should be disabled. Avatar gating restricts uploading of avatars to people with the `system_avatar_access` Tag or `admin_avatar_access` Tag — default `False` |
| `disableCaptcha` | boolean |  | Unknown — default `True` |
| `disableCommunityLabs` | boolean | ✓ | Toggles if the Community Labs should be disabled — default `False` |
| `disableCommunityLabsPromotion` | boolean | ✓ | Toggles if promotion out of Community Labs should be disabled — default `False` |
| `disableEmail` | boolean | ✓ | Unknown — default `False` |
| `disableEventStream` | boolean | ✓ | Toggles if Analytics should be disabled. — default `False` |
| `disableFeedbackGating` | boolean | ✓ | Toggles if feedback gating should be disabled. Feedback gating restricts submission of feedback (reporting a World or User) to people with the `system_feedback_access` Tag. — default `False` |
| `disableFrontendBuilds` | boolean | ✓ | Unknown, probably toggles compilation of frontend web builds? So internal flag? — default `False` |
| `disableGiftDrops` | boolean | ✓ | Toggles if gift drops should be disabled — default `False` |
| `disableHello` | boolean | ✓ | Unknown — default `False` |
| `disableOculusSubs` | boolean | ✓ | Toggles if signing up for Subscriptions in Oculus is disabled or not. — default `False` |
| `disableRegistration` | boolean | ✓ | Toggles if new user account registration should be disabled. — default `False` |
| `disableSteamNetworking` | boolean | ✓ | Toggles if Steam Networking should be disabled. VRChat these days uses Photon Unity Networking (PUN) instead. — default `True` |
| `disableTwoFactorAuth` | boolean | ✓ | Toggles if 2FA should be disabled. — default `False` — **deprecated** |
| `disableUdon` | boolean | ✓ | Toggles if Udon should be universally disabled in-game. — default `False` |
| `disableUpgradeAccount` | boolean | ✓ | Toggles if account upgrading "linking with Steam/Oculus" should be disabled. — default `False` |
| `downloadLinkWindows` | string | ✓ | Download link for game on the Oculus Rift website. |
| `downloadUrls` | [`APIConfigDownloadURLList`](a-c.md#schema-apiconfigdownloadurllist) | ✓ |  |
| `dynamicWorldRows` | [`DynamicContentRow`](d-f.md#schema-dynamiccontentrow)[] | ✓ | Array of DynamicWorldRow objects, used by the game to display the list of world rows |
| `economyLedgerBackfill` | boolean |  | Unknown |
| `economyLedgerMigrationStop` | string |  | Unknown |
| `economyLedgerMode` | string | ✓ | Unknown |
| `economyPauseEnd` | [`ColonlessOffsetDateTime`](a-c.md#schema-colonlessoffsetdatetime) | ✓ |  |
| `economyPauseStart` | [`ColonlessOffsetDateTime`](a-c.md#schema-colonlessoffsetdatetime) | ✓ |  |
| `economyPurchaseRepairEnabled` | boolean | ✓ | Unknown |
| `economyState` | integer | ✓ | Unknown — default `1` |
| `enableVRCPlusWorldLists` | boolean |  |  |
| `eventShelfCampaigns` | [`APIConfigEventShelfCampaign`](a-c.md#schema-apiconfigeventshelfcampaign)[] |  |  |
| `events` | [`APIConfigEvents`](a-c.md#schema-apiconfigevents) | ✓ |  |
| `forceUseLatestWorld` | boolean | ✓ | Unknown — default `True` |
| `giftDisplayType` | string | ✓ | Display type of gifts |
| `globalCacheVersion` | integer |  |  |
| `globalCacheVersionDefault` | integer |  |  |
| `googleApiClientId` | string | ✓ | Unknown — default `827942544393-r2ouvckvouldn9dg9uruseje575e878f.apps.googleusercontent.com` |
| `googleApiUnityClientId` | string |  |  |
| `homeWorldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `homepageRedirectTarget` | string | ✓ | Redirect target if you try to open the base API domain in your browser — default `https://hello.vrchat.com` |
| `hubWorldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `imageHostUrlList` | string[] | ✓ | A list of explicitly allowed origins that worlds can request images from via the Udon's [VRCImageDownloader#DownloadImage](https://creators.vrchat.com/worlds/udon/image-loading/#downloadimage). |
| `iosAppVersion` | string[] | ✓ | Current app version for iOS |
| `iosVersion` | [`APIConfigIOSVersion`](a-c.md#schema-apiconfigiosversion) | ✓ | Current version for iOS |
| `jobsEmail` | string | ✓ | VRChat's job application email |
| `loadingScreenWeights` | [`APIConfigLoadingScreenWeightsByAudience`](a-c.md#schema-apiconfigloadingscreenweightsbyaudience) |  | Relative weight of each info-push category on the loading screen, per audience. |
| `lowMemoryGoHomeTimeout` | [`APIConfigLowMemoryGoHomeTimeout`](a-c.md#schema-apiconfiglowmemorygohometimeout) |  | Low-memory timeout, keyed by platform. |
| `maxUserEmoji` | integer | ✓ | The maximum number of custom emoji each user may have at a given time. — default `18` |
| `maxUserStickers` | integer | ✓ | The maximum number of custom stickers each user may have at a given time. — default `18` |
| `maximumUnityVersionForUploads` | string |  |  |
| `minSupportedClientBuildNumber` | [`APIConfigMinSupportedClientBuildNumber`](a-c.md#schema-apiconfigminsupportedclientbuildnumber) | ✓ | Minimum supported client build number for various platforms |
| `minimumUnityVersionForUploads` | string | ✓ | Minimum Unity version required for uploading assets — default `2019.0.0f1` |
| `moderationEmail` | string | ✓ | VRChat's moderation related email |
| `notAllowedToSelectAvatarInPrivateWorldMessage` | string | ✓ | Used in-game to notify a user they aren't allowed to select avatars in private worlds |
| `offlineAnalysis` | [`APIConfigOfflineAnalysis`](a-c.md#schema-apiconfigofflineanalysis) | ✓ | Whether to allow offline analysis |
| `photonNameserverOverrides` | string[] | ✓ | Unknown |
| `photonPublicKeys` | string[] | ✓ | Unknown |
| `player-url-resolver-sha1` | string | ✓ | Currently used youtube-dl.exe hash in SHA1-delimited format |
| `player-url-resolver-sha1-gfn-override` | string |  | Overrides `player-url-resolver-sha1` on GeForce Now. |
| `player-url-resolver-version` | string | ✓ | Currently used youtube-dl.exe version |
| `player-url-resolver-version-gfn-override` | string |  | Overrides `player-url-resolver-version` on GeForce Now. |
| `profileDefaults` | [`APIConfigProfileDefaults`](a-c.md#schema-apiconfigprofiledefaults) |  |  |
| `propComponentList` | string[] |  | SDK3 component type names. |
| `publicKey` | string | ✓ | Public key, hex encoded |
| `questMinimumLowMemoryThreshold` | [`APIConfigQuestMinimumLowMemoryThreshold`](a-c.md#schema-apiconfigquestminimumlowmemorythreshold) |  | Low-memory threshold, keyed by platform. |
| `reportCategories` | [`APIConfigReportCategories`](a-c.md#schema-apiconfigreportcategories) | ✓ | Categories available for reporting objectionable content |
| `reportFormUrl` | string | ✓ | URL to the report form — default `https://help.vrchat.com/hc/en-us/requests/new?ticket_form_id=1500000182242&tf_360056455174=user_report&tf_360057451993={userId}&tf_1500001445142={reportedId}&tf_subject={reason} {category} By {contentType} {reportedName}&tf_description={description}` |
| `reportOptions` | [`APIConfigReportOptions`](a-c.md#schema-apiconfigreportoptions) | ✓ | Options for reporting content. Select a key+value from this mapping as the `type` of the report. Select one key+value from the object at reportOptions[type] as the `category` of the report. reportCategories[category] contains user-facing text to display for all possible categories. Select one value from the array at reportOptions[type][category] as the `reason` of the report. reportReasons[reason] contains user-facing text to display for all possible categories. |
| `reportReasons` | [`APIConfigReportReasons`](a-c.md#schema-apiconfigreportreasons) | ✓ | Reasons available for submitting a report |
| `requireAgeVerificationBetaTag` | boolean | ✓ |  |
| `sdkDeveloperFaqUrl` | string | ✓ | Link to the developer FAQ |
| `sdkDiscordUrl` | string | ✓ | Link to the official VRChat Discord |
| `sdkNotAllowedToPublishMessage` | string | ✓ | Used in the SDK to notify a user they aren't allowed to upload avatars/worlds yet |
| `sdkUnityVersion` | string | ✓ | Unity version supported by the SDK |
| `stringHostUrlList` | string[] | ✓ | A list of explicitly allowed origins that worlds can request strings from via the Udon's [VRCStringDownloader.LoadUrl](https://creators.vrchat.com/worlds/udon/string-loading/#ivrcstringdownload). |
| `supportEmail` | string | ✓ | VRChat's support email |
| `supportFormUrl` | string | ✓ | VRChat's support form |
| `timeOutWorldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `timekeeping` | boolean | ✓ | Unknown — default `True` |
| `tutorialWorldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `updateRateMsMaximum` | integer | ✓ | Unknown |
| `updateRateMsMinimum` | integer | ✓ | Unknown |
| `updateRateMsNormal` | integer | ✓ | Unknown |
| `updateRateMsUdonManual` | integer | ✓ | Unknown |
| `uploadAnalysisPercent` | integer | ✓ | Unknown |
| `urlList` | string[] | ✓ | List of allowed URLs that bypass the "Allow untrusted URL's" setting in-game |
| `useReliableUdpForVoice` | boolean | ✓ | Unknown — default `False` |
| `viveWindowsUrl` | string | ✓ | Download link for game on the Steam website. |
| `voiceMaxPlaybackSourcesMobile` | integer |  |  |
| `voiceMaxPlaybackSourcesPC` | integer |  |  |
| `websocketMaxFriendsRefreshDelay` | integer | ✓ | Unknown — default `900` |
| `websocketQuickReconnectTime` | integer | ✓ | Unknown — default `2` |
| `websocketReconnectMaxDelay` | integer | ✓ | Unknown — default `2` |
| `whiteListedAssetUrls` | string[] | ✓ | List of allowed URLs that are allowed to host avatar assets |


#### `APIConfigAccessLogsURLs` { #schema-apiconfigaccesslogsurls }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `Default` | string (uri) |  |  |
| `Pico` | string (uri) |  |  |
| `Quest` | string (uri) |  |  |
| `XRElite` | string (uri) |  |  |


#### `APIConfigAnnouncement` { #schema-apiconfigannouncement }

Public Announcement

| Field | Type | Req | Description |
|---|---|:--:|---|
| `name` | string | ✓ | Announcement name |
| `text` | string | ✓ | Announcement text |


#### `APIConfigAudioConfig` { #schema-apiconfigaudioconfig }

Global configuration for Steam Audio

| Field | Type | Req | Description |
|---|---|:--:|---|
| `eq` | number | ✓ | Unknown |
| `nearFieldILDNudge` | number | ✓ | Unknown |
| `nearFieldILDNudgeDistance` | number | ✓ | Unknown |
| `nearFieldILDNudgeEarRadius` | number | ✓ | Unknown |
| `nearFieldILDNudgeEarTranslate` | number |  |  |
| `perEarDirectionalityEarRadius` | number | ✓ | Unknown |
| `perEarDirectionalityFadeDistance` | number | ✓ | Unknown |
| `perEarDirectionalityMaxScale` | number | ✓ | Unknown |
| `perEarDirectionalityPCFactor` | number | ✓ | Unknown |
| `trackingScaleMax` | number | ✓ | Unknown |
| `trackingScaleMin` | number | ✓ | Unknown |
| `trackingScaleMultiplier` | number | ✓ | Unknown |
| `useLegacyILDNudging` | boolean |  |  |


#### `APIConfigAvatarPerfLimiter` { #schema-apiconfigavatarperflimiter }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `AndroidMobile` | [`PerformanceLimiterInfo`](p-r.md#schema-performancelimiterinfo) | ✓ |  |
| `PC` | [`PerformanceLimiterInfo`](p-r.md#schema-performancelimiterinfo) | ✓ |  |
| `Pico` | [`PerformanceLimiterInfo`](p-r.md#schema-performancelimiterinfo) | ✓ |  |
| `Quest` | [`PerformanceLimiterInfo`](p-r.md#schema-performancelimiterinfo) | ✓ |  |
| `XRElite` | [`PerformanceLimiterInfo`](p-r.md#schema-performancelimiterinfo) | ✓ |  |
| `iOSMobile` | [`PerformanceLimiterInfo`](p-r.md#schema-performancelimiterinfo) | ✓ |  |


#### `APIConfigConstants` { #schema-apiconfigconstants }

Constants

| Field | Type | Req | Description |
|---|---|:--:|---|
| `GROUPS` | [`APIConfigConstantsGroups`](a-c.md#schema-apiconfigconstantsgroups) | ✓ | Group-related constants |
| `INSTANCE` | [`APIConfigConstantsInstance`](a-c.md#schema-apiconfigconstantsinstance) | ✓ | Instance-related constants |
| `LANGUAGE` | [`APIConfigConstantsLanguage`](a-c.md#schema-apiconfigconstantslanguage) | ✓ | Language-related constants |


#### `APIConfigConstantsGroups` { #schema-apiconfigconstantsgroups }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `CAPACITY` | integer |  | Maximum group capacity — default `100000` |
| `GROUP_TRANSFER_REQUIREMENTS` | string[] |  | Requirements for transferring group ownership |
| `MAX_INVITES_REQUESTS` | integer |  | Maximum number of invite requests — default `50` |
| `MAX_JOINED` | integer |  | Maximum number of joined groups — default `100` |
| `MAX_JOINED_PLUS` | integer |  | Maximum number of joined groups for VRChat Plus members — default `200` |
| `MAX_LANGUAGES` | integer |  | Maximum number of supported languages — default `10` |
| `MAX_LINKS` | integer |  | Maximum number of group links — default `3` |
| `MAX_MANAGEMENT_ROLES` | integer |  | Maximum number of management roles in a group — default `5` |
| `MAX_OWNED` | integer |  | Maximum number of groups a user can own — default `5` |
| `MAX_ROLES` | integer |  | Maximum number of roles in a group — default `50` |


#### `APIConfigConstantsInstance` { #schema-apiconfigconstantsinstance }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `POPULATION_BRACKETS` | [`APIConfigConstantsInstancePopulationBrackets`](a-c.md#schema-apiconfigconstantsinstancepopulationbrackets) |  | Population brackets based on instance population |


#### `APIConfigConstantsInstancePopulationBracket` { #schema-apiconfigconstantsinstancepopulationbracket }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `max` | integer |  | Maximum population of an instance in the bracket |
| `min` | integer |  | Minimum population of an instance in the bracket |


#### `APIConfigConstantsInstancePopulationBrackets` { #schema-apiconfigconstantsinstancepopulationbrackets }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `CROWDED` | [`APIConfigConstantsInstancePopulationBracket`](a-c.md#schema-apiconfigconstantsinstancepopulationbracket) |  | Crowded population range |
| `FEW` | [`APIConfigConstantsInstancePopulationBracket`](a-c.md#schema-apiconfigconstantsinstancepopulationbracket) |  | Few population range |
| `MANY` | [`APIConfigConstantsInstancePopulationBracket`](a-c.md#schema-apiconfigconstantsinstancepopulationbracket) |  | Many population range |


#### `APIConfigConstantsLanguage` { #schema-apiconfigconstantslanguage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `SPOKEN_LANGUAGE_OPTIONS` | [`APIConfigConstantsLanguageSpokenOptions`](a-c.md#schema-apiconfigconstantslanguagespokenoptions) |  | Supported spoken language options |


#### `APIConfigConstantsLanguageSpokenOptions` { #schema-apiconfigconstantslanguagespokenoptions }

Type: `object`


#### `APIConfigDownloadURLList` { #schema-apiconfigdownloadurllist }

Download links for various development assets.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bootstrap` | string | ✓ | Download link for ??? |
| `sdk2` | string | ✓ | Download link for legacy SDK2 — **deprecated** |
| `sdk3-avatars` | string | ✓ | Download link for SDK3 for Avatars |
| `sdk3-worlds` | string | ✓ | Download link for SDK3 for Worlds |
| `vcc` | string | ✓ | Download link for the Creator Companion |


#### `APIConfigEventShelfCampaign` { #schema-apiconfigeventshelfcampaign }

A seasonal campaign a group event can be listed under.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `key` | string | ✓ |  |
| `name` | string | ✓ |  |


#### `APIConfigEvents` { #schema-apiconfigevents }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `distanceClose` | integer | ✓ | Unknown |
| `distanceFactor` | integer | ✓ | Unknown |
| `distanceFar` | integer | ✓ | Unknown |
| `groupDistance` | integer | ✓ | Unknown |
| `maximumBunchSize` | integer | ✓ | Unknown |
| `notVisibleFactor` | integer | ✓ | Unknown |
| `playerOrderBucketSize` | integer | ✓ | Unknown |
| `playerOrderFactor` | integer | ✓ | Unknown |
| `slowUpdateFactorThreshold` | integer | ✓ | Unknown |
| `useDirectPlayerSerialization` | boolean | ✓ | Unknown |
| `useSparseRotationForPlayerSerialization` | boolean |  |  |
| `viewSegmentLength` | integer | ✓ | Unknown |


#### `APIConfigIOSVersion` { #schema-apiconfigiosversion }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `major` | integer | ✓ |  |
| `minor` | integer | ✓ |  |


#### `APIConfigLoadingScreenWeights` { #schema-apiconfigloadingscreenweights }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `announcement` | integer |  |  |
| `informational` | integer |  |  |
| `promotional` | integer |  |  |


#### `APIConfigLoadingScreenWeightsByAudience` { #schema-apiconfigloadingscreenweightsbyaudience }

Type: `object`


#### `APIConfigLowMemoryGoHomeTimeout` { #schema-apiconfiglowmemorygohometimeout }

Type: `object`


#### `APIConfigLowMemoryGoHomeTimeoutValue` { #schema-apiconfiglowmemorygohometimeoutvalue }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `timeout` | integer |  |  |


#### `APIConfigMinSupportedClientBuildNumber` { #schema-apiconfigminsupportedclientbuildnumber }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `AppStore` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `Default` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `Firebase` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `FirebaseiOS` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `GooglePlay` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `PC` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `PicoStore` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `QuestAppLab` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) |  |  |
| `QuestStore` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `TestFlight` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |
| `XRElite` | [`PlatformBuildInfo`](p-r.md#schema-platformbuildinfo) | ✓ |  |


#### `APIConfigOfflineAnalysis` { #schema-apiconfigofflineanalysis }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `android` | boolean |  | Whether to allow offline analysis — default `True` |
| `standalonewindows` | boolean |  | Whether to allow offline analysis — default `True` |


#### `APIConfigProfileDefaults` { #schema-apiconfigprofiledefaults }

Default profile theme colors.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `backgroundGradientBottom` | [`Color`](a-c.md#schema-color) |  |  |
| `backgroundGradientTop` | [`Color`](a-c.md#schema-color) |  |  |
| `themeButtonColor` | [`Color`](a-c.md#schema-color) |  |  |
| `themeIconColor` | [`Color`](a-c.md#schema-color) |  |  |
| `themeSubtextColor` | [`Color`](a-c.md#schema-color) |  |  |


#### `APIConfigQuestMinimumLowMemoryThreshold` { #schema-apiconfigquestminimumlowmemorythreshold }

Type: `object`


#### `APIConfigReportCategories` { #schema-apiconfigreportcategories }

Type: `object`


#### `APIConfigReportOptions` { #schema-apiconfigreportoptions }

Type: `object`


#### `APIConfigReportOptionsValue` { #schema-apiconfigreportoptionsvalue }

Type: `object`


#### `APIConfigReportReasons` { #schema-apiconfigreportreasons }

Type: `object`


#### `APIHealth` { #schema-apihealth }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buildVersionTag` | string | ✓ |  |
| `ok` | boolean | ✓ |  |
| `serverName` | string | ✓ |  |


#### `AccountDeletionLog` { #schema-accountdeletionlog }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `dateTime` | string (date-time) |  | Date and time of the deletion request. |
| `deletionScheduled` | string (date-time) |  | When the deletion is scheduled to happen, standard is 14 days after the request. |
| `message` | string |  | Typically "Deletion requested" or "Deletion canceled". Other messages like "Deletion completed" may exist, but are these are not possible to see as a regular user. — default `Deletion requested` |


#### `AccountStanding` { #schema-accountstanding }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `issueClearDays` | integer | ✓ |  |
| `sanctions` | [`Unknown`](s-u.md#schema-unknown)[] | ✓ |  |
| `standing` | [`AccountStandingStatus`](a-c.md#schema-accountstandingstatus) | ✓ |  |


#### `AccountStandingStatus` { #schema-accountstandingstatus }

Type: `string`


#### `AddFavoriteRequest` { #schema-addfavoriterequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `favoriteId` | string | ✓ | Must be either AvatarID, WorldID or UserID. |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ | Tags indicate which group this favorite belongs to. Adding multiple groups makes it show up in all. Removing it from one in that case removes it from all. |
| `type` | [`FavoriteType`](d-f.md#schema-favoritetype) | ✓ |  |


#### `AddGroupGalleryImageRequest` { #schema-addgroupgalleryimagerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileId` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |


#### `AdminAssetBundle` { #schema-adminassetbundle }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `_created_at` | string (date-time) | ✓ |  |
| `_updated_at` | string (date-time) | ✓ |  |
| `assetType` | string | ✓ |  |
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `authorName` | string | ✓ |  |
| `description` | string | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `thumbnailImageUrl` | string | ✓ |  |
| `unityPackageUrl` | string | ✓ |  |
| `unityPackages` | [`AdminUnityPackage`](a-c.md#schema-adminunitypackage)[] | ✓ |  |


#### `AdminUnityPackage` { #schema-adminunitypackage }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string | ✓ |  |
| `assetVersion` | integer | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `unityVersion` | string | ✓ | default `2022.3.22f1-DWR` |
| `variant` | string | ✓ |  |


#### `AgeVerificationStatus` { #schema-ageverificationstatus }

Age verification status of the user. If the user is not age verified, the status is always `hidden` and cannot be changed. If the user is age verified and is 18+, the status can be changed to either `hidden` or `plus18`. The current user profile can be checked reliably for 18+ status using the `isAdult` member. Older responses carried a third value, `verified`, which VRChat no longer returns.

Enum: `18+`, `hidden`


#### `AgeVerificationStatusResult` { #schema-ageverificationstatusresult }

The caller's age verification status.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `status` | string | ✓ |  |


#### `AgeVerified` { #schema-ageverified }

`true` if, user is age verified (not 18+).

Type: `boolean`


#### `Agreement` { #schema-agreement }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `agreementCode` | [`AgreementCode`](a-c.md#schema-agreementcode) | ✓ |  |
| `agreementFulltext` | string |  | The full text of the agreement. |
| `contentId` | string | ✓ | The id of the content being uploaded, such as a WorldID, AvatarID, or PropID. |
| `created` | string (datetime) | ✓ | When the agreement was created |
| `id` | string | ✓ | The id of the agreement. |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `version` | integer | ✓ | The version of the agreement. |


#### `AgreementCode` { #schema-agreementcode }

The type of agreement.

Type: `string`


#### `AgreementRequest` { #schema-agreementrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `agreementCode` | [`AgreementCode`](a-c.md#schema-agreementcode) | ✓ |  |
| `agreementFulltext` | string | ✓ | The full text of the agreement (currently `By clicking OK, I certify that I have the necessary rights to upload this content and that it will not infringe on any third-party legal or intellectual property rights.`). |
| `contentId` | string | ✓ | The id of the content being uploaded, such as a WorldID, AvatarID, or PropID. |
| `version` | integer | ✓ | The version of the agreement (currently `1`). |


#### `AgreementStatus` { #schema-agreementstatus }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `agreed` | boolean | ✓ | Whether the user has agreed for this content. |
| `agreementCode` | [`AgreementCode`](a-c.md#schema-agreementcode) | ✓ |  |
| `contentId` | string | ✓ | The id of the content being uploaded, such as a WorldID, AvatarID, or PropID. |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `version` | integer | ✓ | The version of the agreement. |


#### `AttributionID` { #schema-attributionid }

Type: `string`


#### `Avatar` { #schema-avatar }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acknowledgements` | string |  |  |
| `activeAssetReviewId` | string |  | Only present for the avatar author on avatars under active review. |
| `assetUrl` | string |  | Not present from general search `/avatars`, only on specific requests `/avatars/{avatarId}`. |
| `assetUrlObject` | [`AvatarAssetURLObject`](a-c.md#schema-avatarasseturlobject) |  | Not present from general search `/avatars`, only on specific requests `/avatars/{avatarId}`. **Deprecation:** `Object` has unknown usage/fields, and is always empty. Use normal `Url` field instead. |
| `attribution` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `authorId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `authorName` | string | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `description` | string | ✓ |  |
| `featured` | boolean | ✓ | default `False` |
| `highestPrice` | integer |  |  |
| `id` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `listingDate` | string | ✓ |  |
| `lock` | boolean |  |  |
| `lowestPrice` | integer |  |  |
| `major_updated_at` | string (date-time) | ✓ |  |
| `name` | string | ✓ |  |
| `pendingUpload` | boolean |  | default `False` |
| `performance` | [`AvatarPerformance`](a-c.md#schema-avatarperformance) | ✓ |  |
| `productId` | string |  |  |
| `publishedListings` | [`AvatarPublishedListing`](a-c.md#schema-avatarpublishedlisting)[] |  |  |
| `releaseStatus` | [`ReleaseStatus`](p-r.md#schema-releasestatus) | ✓ |  |
| `searchable` | boolean |  | default `False` |
| `styles` | [`AvatarStyles`](a-c.md#schema-avatarstyles) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `thumbnailImageUrl` | string | ✓ |  |
| `unityPackageUrl` | string | ✓ |  |
| `unityPackageUrlObject` | [`AvatarUnityPackageURLObject`](a-c.md#schema-avatarunitypackageurlobject) | ✓ | **Deprecation:** `Object` has unknown usage/fields, and is always empty. Use normal `Url` field instead. — **deprecated** |
| `unityPackages` | [`UnityPackage`](s-u.md#schema-unitypackage)[] | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |
| `version` | integer | ✓ | default `0` |


#### `AvatarAssetURLObject` { #schema-avatarasseturlobject }

Type: `object`


#### `AvatarID` { #schema-avatarid }

Type: `string`


#### `AvatarList` { #schema-avatarlist }

A page of avatar search results.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `hasNext` | boolean | ✓ |  |
| `results` | [`Avatar`](a-c.md#schema-avatar)[] | ✓ |  |
| `totalCount` | integer | ✓ |  |


#### `AvatarModeration` { #schema-avatarmoderation }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `avatarModerationType` | [`AvatarModerationType`](a-c.md#schema-avatarmoderationtype) | ✓ |  |
| `created` | string (date-time) | ✓ |  |
| `targetAvatarId` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |


#### `AvatarModerationCreated` { #schema-avatarmoderationcreated }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `avatarModerationType` | [`AvatarModerationType`](a-c.md#schema-avatarmoderationtype) | ✓ |  |
| `created` | integer (int64) | ✓ | Timestamp in milliseconds since Unix epoch |
| `targetAvatarId` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |


#### `AvatarModerationType` { #schema-avatarmoderationtype }

Type: `string`


#### `AvatarPerformance` { #schema-avatarperformance }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `android` | [`PerformanceRatings`](p-r.md#schema-performanceratings) |  |  |
| `android-sort` | integer |  |  |
| `ios` | [`PerformanceRatings`](p-r.md#schema-performanceratings) |  |  |
| `ios-sort` | integer |  |  |
| `standalonewindows` | [`PerformanceRatings`](p-r.md#schema-performanceratings) |  |  |
| `standalonewindows-sort` | integer |  |  |


#### `AvatarPublishedListing` { #schema-avatarpublishedlisting }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `displayName` | string |  |  |
| `imageId` | string |  |  |
| `listingId` | string |  |  |
| `listingType` | [`ProductListingType`](p-r.md#schema-productlistingtype) |  |  |
| `priceTokens` | integer |  |  |


#### `AvatarStyle` { #schema-avatarstyle }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | [`AvatarStyleID`](a-c.md#schema-avatarstyleid) | ✓ |  |
| `styleName` | string | ✓ |  |


#### `AvatarStyleID` { #schema-avatarstyleid }

Type: `string`


#### `AvatarStyles` { #schema-avatarstyles }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `primary` | string |  |  |
| `secondary` | string |  |  |
| `supplementary` | string[] |  |  |


#### `AvatarUnityPackageURLObject` { #schema-avatarunitypackageurlobject }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `unityPackageUrl` | string |  |  |


#### `Badge` { #schema-badge }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assignedAt` | string (date-time) |  | only present in CurrentUser badges |
| `badgeDescription` | string | ✓ |  |
| `badgeId` | [`BadgeID`](a-c.md#schema-badgeid) | ✓ |  |
| `badgeImageUrl` | string | ✓ | direct url to image |
| `badgeName` | string | ✓ |  |
| `hidden` | boolean |  | only present in CurrentUser badges |
| `isQuantifiable` | boolean |  |  |
| `showcased` | boolean | ✓ |  |
| `updatedAt` | string (date-time) |  | only present in CurrentUser badges |


#### `BadgeID` { #schema-badgeid }

Type: `string`


#### `Balance` { #schema-balance }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `balance` | integer | ✓ | default `0` |
| `noTransactions` | boolean |  |  |
| `tiliaResponse` | boolean |  |  |


#### `BanGroupMemberRequest` { #schema-bangroupmemberrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `BannerType` { #schema-bannertype }

Enum: `avatarBanner`, `color`, `customImage`


#### `BareError` { #schema-bareerror }

An error body carrying only a message string. Unlike `Error`, there is no nested object and no `status_code`, so a consumer that assumes the usual shape will read `undefined` from it.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `error` | string | ✓ |  |


#### `Beta` { #schema-beta }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean | ✓ |  |
| `betaAppId` | string |  |  |
| `betaGroupId` | string |  |  |
| `betaName` | string | ✓ |  |
| `created_at` | string (date-time) | ✓ |  |
| `id` | string | ✓ |  |
| `lastSynchronizedAt` | string (date-time) |  |  |
| `type` | string | ✓ |  |
| `updated_at` | string (date-time) | ✓ |  |
| `userFields` | object | ✓ | The fields a registration must supply, keyed by field name. |


#### `BetaUserField` { #schema-betauserfield }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `allowedValues` | string[] |  |  |
| `excludeFromAnalytics` | boolean |  |  |
| `required` | boolean | ✓ |  |


#### `BoopRequest` { #schema-booprequest }

See NotificationDetailBoop; either inventoryItemId (accessed through .id) by itself, or emojiId (accessed through .metadata.fileId or built-in emoji name) with optional emojiVersion

| Field | Type | Req | Description |
|---|---|:--:|---|
| `emojiId` | [`EmojiID`](d-f.md#schema-emojiid) |  |  |
| `emojiVersion` | integer |  |  |
| `inventoryItemId` | [`InventoryItemID`](g-i.md#schema-inventoryitemid) |  |  |


#### `CalendarDayOfWeek` { #schema-calendardayofweek }

The day of the week, used for recurring events.

Enum: `FR`, `MO`, `SA`, `SU`, `TH`, `TU`, `WE`


#### `CalendarEvent` { #schema-calendarevent }

An event scheduled on a group's calendar

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessType` | [`CalendarEventAccess`](a-c.md#schema-calendareventaccess) | ✓ |  |
| `category` | [`CalendarEventCategory`](a-c.md#schema-calendareventcategory) | ✓ |  |
| `closeInstanceAfterEndMinutes` | integer |  |  |
| `createdAt` | string (date-time) |  |  |
| `deletedAt` | string (date-time) |  |  |
| `description` | string | ✓ |  |
| `durationInMs` | integer (int64) |  |  |
| `endsAt` | string (date-time) | ✓ |  |
| `featured` | boolean |  |  |
| `guestEarlyJoinMinutes` | integer |  |  |
| `hostEarlyJoinMinutes` | integer |  |  |
| `id` | [`CalendarID`](a-c.md#schema-calendarid) | ✓ |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) \| null |  |  |
| `imageUrl` | string |  |  |
| `interestedFriendCount` | integer |  |  |
| `interestedUserCount` | integer |  |  |
| `isDraft` | boolean |  |  |
| `languages` | [`LanguageCode`](j-l.md#schema-languagecode)[] |  | Languages that might be spoken at this event |
| `linkedInstanceCount` | integer |  |  |
| `occurrenceKind` | [`CalendarEventOccurrenceKind`](a-c.md#schema-calendareventoccurrencekind) |  |  |
| `occurrenceModified` | boolean |  |  |
| `ownerIconUrl` | string |  | The icon of the group `ownerId` names. |
| `ownerId` | [`GroupID`](g-i.md#schema-groupid) |  |  |
| `ownerName` | string |  | The `name` of the group `ownerId` names. |
| `platforms` | [`CalendarEventPlatform`](a-c.md#schema-calendareventplatform)[] |  |  |
| `recurrence` | [`CalendarEventRecurrence`](a-c.md#schema-calendareventrecurrence) \| null |  |  |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  | Group roles that may join this event |
| `seriesId` | [`CalendarID`](a-c.md#schema-calendarid) \| null |  |  |
| `startsAt` | string (date-time) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  | Custom tags for this event |
| `title` | string | ✓ |  |
| `type` | string |  |  |
| `updatedAt` | string (date-time) |  |  |
| `userInterest` | [`CalendarEventUserInterest`](a-c.md#schema-calendareventuserinterest) |  |  |
| `usesInstanceOverflow` | boolean |  |  |


#### `CalendarEventAccess` { #schema-calendareventaccess }

Who the event is for

Enum: `group`, `public`


#### `CalendarEventCategory` { #schema-calendareventcategory }

The activity intended to take place at an event

Enum: `arts`, `avatars`, `dance`, `education`, `exploration`, `film_media`, `gaming`, `hangout`, `music`, `other`, `performance`, `roleplaying`, `wellness`


#### `CalendarEventDiscovery` { #schema-calendareventdiscovery }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `nextCursor` | string |  | Pass back as the `nextCursor` query parameter to read the page after this one. |
| `results` | [`CalendarEvent`](a-c.md#schema-calendarevent)[] | ✓ |  |


#### `CalendarEventDiscoveryInclusion` { #schema-calendareventdiscoveryinclusion }

Enum: `exclude`, `include`, `skip`


#### `CalendarEventDiscoveryScope` { #schema-calendareventdiscoveryscope }

Enum: `all`, `live`, `upcoming`


#### `CalendarEventDiscoverySort` { #schema-calendareventdiscoverysort }

Enum: `follows_descending`, `startTime_ascending`, `startTime_descending`


#### `CalendarEventFrequency` { #schema-calendareventfrequency }

The time unit used to specify how often a recurring event occurs.

Enum: `daily`, `monthly`, `weekly`, `yearly`


#### `CalendarEventOccurrenceKind` { #schema-calendareventoccurrencekind }

How an event occurs or recurs. "single" is a standalone event, "series" is a parent specification of a recurring series, and "occurrence" is an individual event in a series.

Enum: `occurrence`, `series`, `single`


#### `CalendarEventPlatform` { #schema-calendareventplatform }

Enum: `android`, `ios`, `standalonewindows`


#### `CalendarEventRecurrence` { #schema-calendareventrecurrence }

Details about how a recurring event will be scheduled. If the event is to be scheduled indefinitely, this will lack an "end" property.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `daysOfWeek` | [`CalendarDayOfWeek`](a-c.md#schema-calendardayofweek)[] |  | Which days of the week the event will be scheduled, only valid/present for "weekly" recurring events |
| `end` | [`CalendarEventRecurrenceEnd`](a-c.md#schema-calendareventrecurrenceend) |  |  |
| `frequency` | [`CalendarEventFrequency`](a-c.md#schema-calendareventfrequency) | ✓ |  |
| `interval` | integer | ✓ | How often the event will be scheduled, in units of "frequency" |
| `timezone` | string | ✓ | The timezone the event will be scheduled in, in Area/Location format |


#### `CalendarEventRecurrenceEnd` { #schema-calendareventrecurrenceend }

Details about how a recurring event stops being scheduled

| Field | Type | Req | Description |
|---|---|:--:|---|
| `count` | integer |  | Required for "afterOccurrences" - The number of times the event will be scheduled before it stops being scheduled |
| `date` | string |  | Required for "afterDate" - The date and time after which the event will stop being scheduled, **without timezone or offset** |
| `type` | [`CalendarEventRecurrenceEndType`](a-c.md#schema-calendareventrecurrenceendtype) | ✓ |  |


#### `CalendarEventRecurrenceEndType` { #schema-calendareventrecurrenceendtype }

How a recurring event stops being scheduled

Enum: `afterDate`, `afterOccurrences`


#### `CalendarEventUserInterest` { #schema-calendareventuserinterest }

The currently logged in user's interest in an event.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `createdAt` | string (date-time) |  |  |
| `isFollowing` | boolean |  |  |
| `updatedAt` | string (date-time) |  |  |


#### `CalendarID` { #schema-calendarid }

Type: `string`


#### `ChangeUserTagsRequest` { #schema-changeusertagsrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ | The tags being added or removed. |


#### `ChangeWorldTagsRequest` { #schema-changeworldtagsrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ | The tags being added or removed. |


#### `CheckDeviceCodeRequest` { #schema-checkdevicecoderequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `deviceCode` | string | ✓ |  |


#### `ColonlessOffsetDateTime` { #schema-colonlessoffsetdatetime }

A date and time in the form of an RFC 3339 `date-time`, except that the UTC offset can be written without its colon, as in `+0000`.

Type: `string (date-time)`


#### `Color` { #schema-color }

Six hexadecimal digits, without a leading `#`.

Type: `string`


#### `ColorOrEmpty` { #schema-colororempty }

A `Color`, or an empty string.

Type: `string`


#### `ConnectedAccountDetails` { #schema-connectedaccountdetails }

Details of an account on another service linked to this one.

Type: `object`


#### `ContentFilter` { #schema-contentfilter }

Flags for content filtering

Enum: `content_adult`, `content_gore`, `content_horror`, `content_sex`, `content_violence`


#### `CosmeticItemType` { #schema-cosmeticitemtype }

Enum: `droneskin`, `iconFrame`, `nameplateEffect`, `portalskin`, `profileBackground`, `profileEffect`, `warpeffect`


#### `CreateAvatarModerationRequest` { #schema-createavatarmoderationrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `avatarModerationType` | [`AvatarModerationType`](a-c.md#schema-avatarmoderationtype) | ✓ |  |
| `targetAvatarId` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |


#### `CreateAvatarRequest` { #schema-createavatarrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string |  |  |
| `assetVersion` | string |  |  |
| `created_at` | [`LocalDateTime`](j-l.md#schema-localdatetime) |  |  |
| `description` | string |  |  |
| `id` | [`AvatarID`](a-c.md#schema-avatarid) |  |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) |  |  |
| `releaseStatus` | [`CreateAvatarRequestReleaseStatus`](a-c.md#schema-createavatarrequestreleasestatus) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `thumbnailImageUrl` | string |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |
| `updated_at` | [`LocalDateTime`](j-l.md#schema-localdatetime) |  |  |
| `version` | integer |  | default `1` |


#### `CreateAvatarRequestReleaseStatus` { #schema-createavatarrequestreleasestatus }

Enum: `hidden`, `private`, `public`


#### `CreateCalendarEventRequest` { #schema-createcalendareventrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `accessType` | [`CalendarEventAccess`](a-c.md#schema-calendareventaccess) | ✓ |  |
| `category` | [`CalendarEventCategory`](a-c.md#schema-calendareventcategory) | ✓ |  |
| `closeInstanceAfterEndMinutes` | integer |  |  |
| `description` | string | ✓ |  |
| `endsAt` | string (date-time) | ✓ | Time the event ends at |
| `featured` | boolean |  | default `False` |
| `guestEarlyJoinMinutes` | integer |  |  |
| `hostEarlyJoinMinutes` | integer |  |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `isDraft` | boolean |  | default `True` |
| `languages` | [`LanguageCode`](j-l.md#schema-languagecode)[] |  |  |
| `occurrenceKind` | [`CalendarEventOccurrenceKind`](a-c.md#schema-calendareventoccurrencekind) |  |  |
| `parentId` | [`CalendarID`](a-c.md#schema-calendarid) |  |  |
| `platforms` | [`CalendarEventPlatform`](a-c.md#schema-calendareventplatform)[] |  |  |
| `recurrence` | [`CalendarEventRecurrence`](a-c.md#schema-calendareventrecurrence) |  |  |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `sendCreationNotification` | boolean | ✓ | Send notification to group members. |
| `startsAt` | string (date-time) | ✓ | Time the event starts at |
| `tags` | string[] |  |  |
| `title` | string | ✓ | Event title |
| `usesInstanceOverflow` | boolean |  |  |


#### `CreateFileRequest` { #schema-createfilerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `extension` | string | ✓ |  |
| `mimeType` | [`CreateFileRequestMIMEType`](a-c.md#schema-createfilerequestmimetype) | ✓ |  |
| `name` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |


#### `CreateFileRequestMIMEType` { #schema-createfilerequestmimetype }

Enum: `application/gzip`, `application/x-adminassetbundle`, `application/x-avatar`, `application/x-avatarbuilderresource`, `application/x-avatarpart`, `application/x-prop`, `application/x-world`, `image/bmp`, `image/gif`, `image/jpeg`, `image/jpg`, `image/png`, `image/svg+xml`, `image/tiff`, `image/webp`, `video/mp4`


#### `CreateFileVersionRequest` { #schema-createfileversionrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `fileMd5` | string |  |  |
| `fileSizeInBytes` | integer |  |  |
| `signatureMd5` | string | ✓ |  |
| `signatureSizeInBytes` | integer | ✓ |  |


#### `CreateGroupAnnouncementRequest` { #schema-creategroupannouncementrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `sendNotification` | boolean |  | Send notification to group members. — default `False` |
| `text` | string | ✓ | Announcement text |
| `title` | string | ✓ | Announcement title |


#### `CreateGroupGalleryRequest` { #schema-creategroupgalleryrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  | Description of the gallery. |
| `membersOnly` | boolean |  | Whether the gallery is members only. — default `False` |
| `name` | string | ✓ | Name of the gallery. |
| `roleIdsToAutoApprove` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToManage` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToSubmit` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |
| `roleIdsToView` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  |  |


#### `CreateGroupInviteRequest` { #schema-creategroupinviterequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `confirmOverrideBlock` | boolean |  | default `True` |
| `userId` | [`UserID`](s-u.md#schema-userid) | ✓ |  |


#### `CreateGroupPostRequest` { #schema-creategrouppostrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageId` | [`FileID`](d-f.md#schema-fileid) |  |  |
| `roleIds` | [`GroupRoleIDList`](g-i.md#schema-grouproleidlist) |  |  |
| `sendNotification` | boolean | ✓ | Send notification to group members. — default `False` |
| `text` | string | ✓ | Post text |
| `title` | string | ✓ | Post title |
| `visibility` | [`GroupPostVisibility`](g-i.md#schema-grouppostvisibility) | ✓ |  |


#### `CreateGroupRequest` { #schema-creategrouprequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `bannerId` | string |  | default `` |
| `description` | string |  |  |
| `iconId` | string |  | default `` |
| `joinState` | [`GroupJoinState`](g-i.md#schema-groupjoinstate) |  |  |
| `name` | string | ✓ |  |
| `privacy` | [`GroupPrivacy`](g-i.md#schema-groupprivacy) |  |  |
| `roleTemplate` | [`GroupRoleTemplate`](g-i.md#schema-grouproletemplate) | ✓ |  |
| `shortCode` | string | ✓ |  |


#### `CreateGroupRoleRequest` { #schema-creategrouprolerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string |  |  |
| `isAddedOnJoin` | boolean |  | default `False` |
| `isSelfAssignable` | boolean |  | default `False` |
| `name` | string | ✓ |  |
| `permissions` | [`GroupPermissions`](g-i.md#schema-grouppermissions)[] |  |  |
| `requiresPurchase` | boolean |  | default `False` |
| `requiresTwoFactor` | boolean |  | default `False` |


#### `CreateInstanceAnnouncementRequest` { #schema-createinstanceannouncementrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `imageId` | string |  |  |
| `imageVersion` | integer |  |  |
| `message` | string | ✓ |  |
| `title` | string | ✓ |  |


#### `CreateInstanceRequest` { #schema-createinstancerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `ageGate` | boolean |  | default `False` |
| `calendarEntryId` | string |  |  |
| `canRequestInvite` | boolean |  | Makes a private instance invite+. A friends instance is rejected. — default `False` |
| `categoryId` | [`InstanceCategoryID`](g-i.md#schema-instancecategoryid) |  |  |
| `closedAt` | string (date-time) |  | The time after which users won't be allowed to join the instance. This doesn't work for public instances. |
| `contentSettings` | [`InstanceContentSettings`](g-i.md#schema-instancecontentsettings) |  |  |
| `description` | string |  |  |
| `displayName` | string |  |  |
| `groupAccessType` | [`GroupAccessType`](g-i.md#schema-groupaccesstype) |  |  |
| `hardClose` | boolean |  | Currently unused, but will eventually be a flag to set if the closing of the instance should kick people. — default `False` |
| `instancePersistenceEnabled` | boolean |  |  |
| `inviteOnly` | boolean |  | default `False` |
| `languages` | [`LanguageTag`](j-l.md#schema-languagetag)[] |  | Returned as the instance's `creationLanguages`. |
| `minimumAvatarPerformance` | [`CreateInstanceRequestMinimumAvatarPerformance`](a-c.md#schema-createinstancerequestminimumavatarperformance) |  |  |
| `ownerId` | [`InstanceOwnerId`](g-i.md#schema-instanceownerid) |  |  |
| `playerPersistenceEnabled` | boolean |  |  |
| `queueEnabled` | boolean |  | default `False` |
| `region` | [`CreateInstanceRequestRegion`](a-c.md#schema-createinstancerequestregion) | ✓ |  |
| `roleIds` | [`GroupRoleID`](g-i.md#schema-grouproleid)[] |  | Group roleIds that are allowed to join if the type is "group" and groupAccessType is "member" |
| `type` | [`InstanceType`](g-i.md#schema-instancetype) | ✓ |  |
| `vibeIds` | [`InstanceVibeID`](g-i.md#schema-instancevibeid)[] |  |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |


#### `CreateInstanceRequestMinimumAvatarPerformance` { #schema-createinstancerequestminimumavatarperformance }

Enum: `Good`, `Medium`, `None`, `Poor`


#### `CreateInstanceRequestRegion` { #schema-createinstancerequestregion }

Enum: `eu`, `jp`, `us`, `use`


#### `CreateJamSubmissionRequest` { #schema-createjamsubmissionrequest }

Submit content for a Jam. Both content upload by submitter and jam submission itself must be made within the jam's designated times.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `contentId` | string | ✓ | The id of the uploaded content (e.g., avatar, world) being submitted. |
| `description` | string | ✓ | A description of the content being submitted. |


#### `CreateListingRequest` { #schema-createlistingrequest }

Observed create-listing payload fields. Additional fields may exist.

| Field | Type | Req | Description |
|---|---|:--:|---|
| `active` | boolean |  |  |
| `description` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |
| `listingType` | [`ProductListingType`](p-r.md#schema-productlistingtype) | ✓ |  |
| `priceTokens` | integer | ✓ |  |
| `productIds` | [`ProductID`](p-r.md#schema-productid)[] | ✓ |  |
| `storeIds` | [`StoreID`](s-u.md#schema-storeid)[] | ✓ |  |


#### `CreateProductRequest` { #schema-createproductrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `description` | string | ✓ |  |
| `displayName` | string | ✓ |  |
| `imageId` | [`FileID`](d-f.md#schema-fileid) | ✓ |  |
| `productType` | [`CreateProductRequestType`](a-c.md#schema-createproductrequesttype) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `useForSubscriberList` | boolean | ✓ |  |


#### `CreateProductRequestType` { #schema-createproductrequesttype }

Enum: `avatar`, `credit`, `inventory`, `listing`, `test_birdy`, `udon`


#### `CreateProfileThemeRequest` { #schema-createprofilethemerequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `buttonColor` | [`Color`](a-c.md#schema-color) | ✓ |  |
| `iconColor` | [`Color`](a-c.md#schema-color) | ✓ |  |
| `name` | string | ✓ |  |
| `subtextColor` | [`Color`](a-c.md#schema-color) | ✓ |  |


#### `CreatePropRequest` { #schema-createproprequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `assetUrl` | string | ✓ |  |
| `assetVersion` | integer | ✓ |  |
| `description` | string | ✓ |  |
| `id` | [`PropID`](p-r.md#schema-propid) | ✓ |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `propSignature` | string |  |  |
| `spawnType` | [`PropSpawnType`](p-r.md#schema-propspawntype) | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `unityVersion` | string | ✓ |  |
| `worldPlacementMask` | [`PropPlacementMask`](p-r.md#schema-propplacementmask) | ✓ |  |


#### `CreateUserModerationRequest` { #schema-createusermoderationrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `expires` | string (date-time) |  |  |
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) |  |  |
| `isPermanent` | boolean |  |  |
| `reason` | string | ✓ |  |
| `type` | [`CreateUserModerationRequestType`](a-c.md#schema-createusermoderationrequesttype) | ✓ |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) |  |  |


#### `CreateUserModerationRequestType` { #schema-createusermoderationrequesttype }

Enum: `avatar`, `ban`, `banpubliconly`, `chat`, `emoji`, `event`, `gallery`, `group`, `hardban`, `icon`, `kick`, `note`, `nuisance`, `print`, `profile`, `publicinstance`, `sticker`, `userimage`, `voice`, `warn`, `warning`, `world`


#### `CreateUserModerationResponse` { #schema-createusermoderationresponse }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `id` | [`ModerationID`](m-o.md#schema-moderationid) | ✓ |  |


#### `CreateWorldRequest` { #schema-createworldrequest }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `aiDisclosure` | string |  |  |
| `assetUrl` | string | ✓ |  |
| `assetVersion` | integer |  |  |
| `authorId` | [`UserID`](s-u.md#schema-userid) |  |  |
| `authorName` | string |  |  |
| `capacity` | integer |  |  |
| `description` | string |  |  |
| `id` | [`WorldID`](v-z.md#schema-worldid) |  |  |
| `imageUrl` | string | ✓ |  |
| `name` | string | ✓ |  |
| `platform` | [`Platform`](p-r.md#schema-platform) |  |  |
| `releaseStatus` | [`CreateWorldRequestReleaseStatus`](a-c.md#schema-createworldrequestreleasestatus) |  |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] |  |  |
| `unityPackageUrl` | string |  |  |
| `unityVersion` | string |  | default `5.3.4p1` |


#### `CreateWorldRequestReleaseStatus` { #schema-createworldrequestreleasestatus }

Type: `string`


#### `CurrentAvatarImageUrl` { #schema-currentavatarimageurl }

When profilePicOverride is not empty, use it instead.

Type: `string`


#### `CurrentAvatarThumbnailImageUrl` { #schema-currentavatarthumbnailimageurl }

When profilePicOverride is not empty, use it instead.

Type: `string`


#### `CurrentUser` { #schema-currentuser }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `acceptedPrivacyVersion` | integer |  |  |
| `acceptedTOSVersion` | integer | ✓ |  |
| `accountDeletionDate` | string (date) |  |  |
| `accountDeletionLog` | [`AccountDeletionLog`](a-c.md#schema-accountdeletionlog)[] |  |  |
| `accountStanding` | [`AccountStandingStatus`](a-c.md#schema-accountstandingstatus) |  |  |
| `activeFriends` | [`UserID`](s-u.md#schema-userid)[] |  |  |
| `ageVerificationStatus` | [`AgeVerificationStatus`](a-c.md#schema-ageverificationstatus) | ✓ |  |
| `ageVerified` | [`AgeVerified`](a-c.md#schema-ageverified) | ✓ |  |
| `allowAvatarCopying` | boolean | ✓ |  |
| `allowWorldsToCountFriendsInInstance` | boolean |  | The "Allow Worlds to Count Friends in Instance" setting, introduced under [Udon Methods for Friend Info](https://ask.vrchat.com/t/developer-update-24-september-2026/48972#p-90922-udon-methods-for-friend-info-13) in the Developer Update of September 24, 2026. |
| `appleDetails` | [`ConnectedAccountDetails`](a-c.md#schema-connectedaccountdetails) |  |  |
| `appleId` | string |  |  |
| `authToken` | string (password) |  | The auth token for NEWLY REGISTERED ACCOUNTS ONLY (/auth/register) |
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `completedTutorials` | string[] |  |  |
| `contentFilters` | [`Tag`](s-u.md#schema-tag)[] |  | These tags begin with `content_` and control content gating |
| `currentAvatar` | [`AvatarID`](a-c.md#schema-avatarid) | ✓ |  |
| `currentAvatarImageUrl` | [`CurrentAvatarImageUrl`](a-c.md#schema-currentavatarimageurl) | ✓ |  |
| `currentAvatarTags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `currentAvatarThumbnailImageUrl` | [`CurrentAvatarThumbnailImageUrl`](a-c.md#schema-currentavatarthumbnailimageurl) | ✓ |  |
| `date_joined` | string (date) | ✓ |  |
| `developerType` | [`DeveloperType`](d-f.md#schema-developertype) | ✓ |  |
| `discordDetails` | [`DiscordDetails`](d-f.md#schema-discorddetails) |  |  |
| `discordId` | [`DiscordID`](d-f.md#schema-discordid) |  |  |
| `displayName` | string | ✓ |  |
| `emailVerified` | boolean | ✓ |  |
| `fallbackAvatar` | [`AvatarID`](a-c.md#schema-avatarid) |  | **deprecated** |
| `friendGroupNames` | string[] | ✓ | Always empty array. — **deprecated** |
| `friendKey` | string | ✓ |  |
| `friendRequestStatus` | [`FriendRequestStatus`](d-f.md#schema-friendrequeststatus) |  |  |
| `friends` | [`UserID`](s-u.md#schema-userid)[] | ✓ |  |
| `googleDetails` | [`ConnectedAccountDetails`](a-c.md#schema-connectedaccountdetails) |  |  |
| `googleId` | string |  |  |
| `hasBirthday` | boolean | ✓ |  |
| `hasDiscordFriendsOptOut` | boolean |  |  |
| `hasEmail` | boolean | ✓ |  |
| `hasLoggedInFromClient` | boolean | ✓ |  |
| `hasPendingEmail` | boolean | ✓ |  |
| `hasSharedConnectionsOptOut` | boolean |  |  |
| `hideContentFilterSettings` | boolean |  |  |
| `homeLocation` | [`WorldID`](v-z.md#schema-worldid) | ✓ |  |
| `iconFrame` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) | ✓ |  |
| `instanceId` | [`InstanceID`](g-i.md#schema-instanceid) |  |  |
| `isAdult` | boolean | ✓ |  |
| `isBoopingEnabled` | boolean |  | default `True` |
| `isEconomyCreator` | boolean |  | default `False` |
| `isFriend` | boolean | ✓ | default `False` |
| `isTemporary` | boolean |  | default `False` |
| `last_activity` | string (date-time) | ✓ |  |
| `last_login` | string (date-time) | ✓ |  |
| `last_mobile` | string (date-time) | ✓ |  |
| `last_platform` | [`Platform`](p-r.md#schema-platform) | ✓ |  |
| `location` | [`LocationID`](j-l.md#schema-locationid) |  |  |
| `nameplateEffect` | string |  |  |
| `note` | string |  |  |
| `obfuscatedEmail` | string | ✓ |  |
| `obfuscatedPendingEmail` | string | ✓ |  |
| `oculusId` | string | ✓ |  |
| `offlineFriends` | [`UserID`](s-u.md#schema-userid)[] |  |  |
| `onlineFriends` | [`UserID`](s-u.md#schema-userid)[] |  |  |
| `pastDisplayNames` | [`PastDisplayName`](p-r.md#schema-pastdisplayname)[] | ✓ |  |
| `personalizationOptOut` | boolean |  |  |
| `picoId` | string |  |  |
| `platform` | string |  |  |
| `platform_history` | [`PlatformHistoryItem`](p-r.md#schema-platformhistoryitem)[] |  |  |
| `presence` | [`CurrentUserPresence`](a-c.md#schema-currentuserpresence) |  |  |
| `profileEffect` | string |  |  |
| `pronouns` | string | ✓ |  |
| `pronounsHistory` | string[] | ✓ |  |
| `queuedInstance` | string |  |  |
| `receiveMobileInvitations` | boolean |  |  |
| `state` | [`UserState`](s-u.md#schema-userstate) | ✓ |  |
| `status` | [`UserStatus`](s-u.md#schema-userstatus) | ✓ |  |
| `statusDescription` | string | ✓ |  |
| `statusFirstTime` | boolean | ✓ |  |
| `statusHistory` | string[] | ✓ |  |
| `steamDetails` | [`ConnectedAccountDetails`](a-c.md#schema-connectedaccountdetails) | ✓ |  |
| `steamId` | string | ✓ |  |
| `tags` | [`Tag`](s-u.md#schema-tag)[] | ✓ |  |
| `temporaryExpiryDate` | [`Unknown`](s-u.md#schema-unknown) \| null |  |  |
| `travelingToInstance` | string |  |  |
| `travelingToLocation` | string |  |  |
| `travelingToWorld` | string |  |  |
| `twitchDetails` | [`ConnectedAccountDetails`](a-c.md#schema-connectedaccountdetails) |  |  |
| `twitchId` | string |  |  |
| `twoFactorAuthEnabled` | boolean | ✓ |  |
| `twoFactorAuthEnabledDate` | string (date-time) |  |  |
| `unsubscribe` | boolean | ✓ |  |
| `updated_at` | string (date-time) |  |  |
| `userLanguage` | string |  |  |
| `userLanguageCode` | string |  |  |
| `username` | string |  | Your own unique name, used during login. Distinct from `displayName`, and never returned for another user. |
| `usesGeneratedPassword` | boolean | ✓ |  |
| `viveId` | string |  |  |
| `worldId` | [`WorldID`](v-z.md#schema-worldid) |  |  |


#### `CurrentUserPresence` { #schema-currentuserpresence }

| Field | Type | Req | Description |
|---|---|:--:|---|
| `avatarImageUrl` | string |  |  |
| `avatarThumbnail` | string |  |  |
| `banner` | string |  |  |
| `bannerColor` | [`ColorOrEmpty`](a-c.md#schema-colororempty) |  |  |
| `bannerType` | [`BannerType`](a-c.md#schema-bannertype) |  |  |
| `bannerUrl` | string |  |  |
| `currentAvatarTags` | string |  |  |
| `debugflag` | string |  |  |
| `displayName` | string |  |  |
| `groups` | [`GroupID`](g-i.md#schema-groupid)[] |  |  |
| `iconFrame` | string |  |  |
| `iconUrl` | string |  |  |
| `id` | [`UserID`](s-u.md#schema-userid) |  |  |
| `instance` | string |  |  |
| `instanceType` | string |  | either an InstanceType or an empty string |
| `isRejoining` | string |  |  |
| `nameplateEffect` | string |  |  |
| `platform` | [`Platform`](p-r.md#schema-platform) \| null |  | either a Platform or an empty string |
| `profileEffect` | string |  |  |
| `profilePicOverride` | string |  |  |
| `status` | string |  | either a UserStatus or empty string |
| `travelingToInstance` | string |  |  |
| `travelingToWorld` | [`LocationID`](j-l.md#schema-locationid) \| null |  |  |
| `userIcon` | string |  |  |
| `world` | [`WorldID`](v-z.md#schema-worldid) \| null |  |  |


