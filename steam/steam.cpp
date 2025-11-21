Steam::Error Steam::create(this Steam& self) {
	if (::SteamAPI_InitEx(nullptr) != k_ESteamAPIInitResult_OK) {
		return Steam::Error::NotRunning;
	}
	self.h_steam_pipe = ::SteamAPI_GetHSteamPipe();
	::SteamAPI_ManualDispatch_Init();
	self.h_auth_ticket = k_HAuthTicketInvalid;
	self.auth_ticket = ctk::ar<u8>::empty();
	self.users.create_auto();
	self.new_items.create_auto();
	return Steam::Error::None;
}

void Steam::destroy(this Steam& self) {
	::SteamAPI_Shutdown();
	self.auth_ticket.destroy();
	for (size_t a = 0; a < self.users.len; ++a) {
		self.users[a]->destroy();
		ctk::mem_free(self.users[a]);
	}
	self.users.destroy();
	self.new_items.destroy();
}

void Steam::update(this Steam& self, atk::D3D11* d3d11) {
	::SteamAPI_ManualDispatch_RunFrame(self.h_steam_pipe);
	CallbackMsg_t callback;
	while (::SteamAPI_ManualDispatch_GetNextCallback(self.h_steam_pipe, &callback)) {
		switch (callback.m_iCallback) {
			case SteamInventoryResultReady_t::k_iCallback: {
				SteamInventoryResultReady_t* result = (SteamInventoryResultReady_t*)callback.m_pubParam;
				if (::SteamAPI_ISteamInventory_GetResultStatus(::SteamInventory(), result->m_handle) == k_EResultOK) {
					u32 item_count;
					if (::SteamAPI_ISteamInventory_GetResultItems(::SteamInventory(), result->m_handle, nullptr, &item_count)) {
						SteamItemDetails_t* items_array = ctk::alloc_space<SteamItemDetails_t>(item_count);
						::SteamAPI_ISteamInventory_GetResultItems(::SteamInventory(), result->m_handle, items_array, &item_count);
						for (size_t a = 0; a < item_count; ++a) {
							u32 value_size = 0;
							NewItem::Origin origin = NewItem::Origin::None;
							if (::SteamAPI_ISteamInventory_GetResultItemProperty(::SteamInventory(), result->m_handle, 0, "origin", nullptr, &value_size) && value_size <= 1024) {
								char origin_str[1024];
								if (::SteamAPI_ISteamInventory_GetResultItemProperty(::SteamInventory(), result->m_handle, 0, "origin", origin_str, &value_size)) {
									if (std::strcmp(origin_str, "sandboxpurchase") == 0) {
										origin = NewItem::Origin::Purchase;
									} else if (std::strcmp(origin_str, "external") == 0) {
										origin = NewItem::Origin::External;
									}
								}
							}
							SteamItemDetails_t item = items_array[a];
							self.new_items.push(NewItem(SteamItem(item.m_itemId, item.m_iDefinition, item.m_unQuantity, item.m_unFlags), origin));
						}
					}
				}
				::SteamAPI_ISteamInventory_DestroyResult(::SteamInventory(), result->m_handle);
				break;
			}
			case PersonaStateChange_t::k_iCallback: {
				PersonaStateChange_t* result = (PersonaStateChange_t*)callback.m_pubParam;
				u64 user_id = result->m_ulSteamID;
				self.trigger_update_user(user_id, d3d11);
				break;
			}
			case AvatarImageLoaded_t::k_iCallback: {
				AvatarImageLoaded_t* result = (AvatarImageLoaded_t*)callback.m_pubParam;
				self.update_user_avatar(d3d11, result->m_steamID.ConvertToUint64(), result->m_iImage);
				break;
			}
			case GetTicketForWebApiResponse_t::k_iCallback: {
				GetTicketForWebApiResponse_t* result = (GetTicketForWebApiResponse_t*)callback.m_pubParam;
				size_t ticket_size = (size_t)result->m_cubTicket;
				self.auth_ticket.create(ticket_size);
				std::memcpy(self.auth_ticket.buf, result->m_rgubTicket, ticket_size);
				break;
			}
		}
		::SteamAPI_ManualDispatch_FreeLastCallback(self.h_steam_pipe);
	}
}

User* Steam::get_user(this Steam& self, u64 user_id) {
	for (size_t a = 0; a < self.users.len; ++a) {
		if (self.users[a]->id == user_id) {
			return self.users[a];
		}
	}
	return nullptr;
}

void Steam::update_user(this Steam& self, atk::D3D11* d3d11, u64 user_id, u64 app_id, const char* name, int avatar_handle) {
	for (size_t a = 0; a < self.users.len; ++a) {
		if (self.users[a]->id == user_id) {
			self.users[a]->app_id = app_id;
			self.users[a]->name.destroy();
			self.users[a]->name = AR_STR(name).clone();
			self.users[a]->update_avatar(d3d11, avatar_handle);
			self.users[a]->version += 1;
		}
	}
	User user;
	user.create(user_id, app_id, name, avatar_handle);
	user.update_avatar(d3d11, avatar_handle);
	self.users.push(ctk::alloc<User>(user));
}

void Steam::update_user_avatar(this Steam& self, atk::D3D11* d3d11, u64 user_id, int avatar_handle) {
	for (size_t a = 0; a < self.users.len; ++a) {
		if (self.users[a]->id == user_id) {
			self.users[a]->update_avatar(d3d11, avatar_handle);
		}
	}
}

void Steam::force_update_app(this Steam& self) {
	::SteamAPI_ISteamApps_MarkContentCorrupt(::SteamApps(), true);
}

void Steam::get_auth_ticket(this Steam& self, const char* identity) {
	if (self.h_auth_ticket != k_HAuthTicketInvalid) {
		return;
	}
	self.h_auth_ticket = ::SteamAPI_ISteamUser_GetAuthTicketForWebApi(::SteamUser(), identity);
}

void Steam::cancel_auth_ticket(this Steam& self) {
	::SteamAPI_ISteamUser_CancelAuthTicket(::SteamUser(), self.h_auth_ticket);
	self.h_auth_ticket = k_HAuthTicketInvalid;
}

u64 Steam::get_user_id(this Steam& self) {
	return ::SteamAPI_ISteamUser_GetSteamID(::SteamUser());
}

void Steam::set_rich_presence(this Steam& self, const char* key, const char* value) {
	::SteamAPI_ISteamFriends_SetRichPresence(::SteamFriends(), key, value);
}

const char* Steam::get_current_game_language(this Steam& self) {
	return ::SteamAPI_ISteamApps_GetCurrentGameLanguage(::SteamApps());
}

void Steam::trigger_update_user(this Steam& self, u64 user_id, atk::D3D11* d3d11) {
	FriendGameInfo_t game_info;
	::SteamAPI_ISteamFriends_GetFriendGamePlayed(::SteamFriends(), user_id, &game_info);
	u64 app_id = game_info.m_gameID.ToUint64();
	const char* user_name = ::SteamAPI_ISteamFriends_GetFriendPersonaName(::SteamFriends(), user_id);
	int user_avatar_handle = ::SteamAPI_ISteamFriends_GetLargeFriendAvatar(::SteamFriends(), user_id);
	self.update_user(d3d11, user_id, app_id, user_name, user_avatar_handle);
}

void Steam::request_user_information(this Steam& self, u64 user_id, bool name_only, atk::D3D11* d3d11) {
	if (::SteamAPI_ISteamFriends_RequestUserInformation(::SteamFriends(), user_id, name_only) == false) {
		self.trigger_update_user(user_id, d3d11);
	}
}

const char* Steam::get_user_name(this Steam& self, u64 user_id) {
	return ::SteamAPI_ISteamFriends_GetFriendPersonaName(::SteamFriends(), user_id);
}

void Steam::open_overlay_url(this Steam& self, const char* url) {
	if (::SteamAPI_ISteamUtils_IsOverlayEnabled(::SteamUtils()) == false) {
		ctk::open_url(url);
		return;
	}
	::SteamAPI_ISteamFriends_ActivateGameOverlayToWebPage(::SteamFriends(), url, k_EActivateGameOverlayToWebPageMode_Modal);
}

void Steam::open_user_page(this Steam& self, u64 user_id) {
	::SteamAPI_ISteamFriends_ActivateGameOverlayToUser(::SteamFriends(), "steamid", user_id);
}

void Steam::open_app_page(this Steam& self, u32 app_id) {
	if (::SteamAPI_ISteamUtils_IsOverlayEnabled(::SteamUtils()) == false) {
		char url[64];
		std::sprintf(url, "https://store.steampowered.com/app/%u", app_id);
		ctk::open_url(url);
		return;
	}
	::SteamAPI_ISteamFriends_ActivateGameOverlayToStore(::SteamFriends(), app_id, k_EOverlayToStoreFlag_AddToCartAndShow);
}

void Steam::start_purchase(this Steam& self, i32 item_id, u32 item_quantity) {
	SteamItemDef_t item_def = item_id;
	::SteamAPI_ISteamInventory_StartPurchase(::SteamInventory(), &item_def, &item_quantity, 1);
}

void Steam::reset_achievements(this Steam& self) {
	::SteamAPI_ISteamUserStats_ResetAllStats(::SteamUserStats(), true);
}

void Steam::add_dev_item(this Steam& self, i32 id, u32 quantity) {
	SteamItemDef_t items[1];
	items[0] = id;
	u32 quantities[1];
	quantities[0] = quantity;
	SteamInventoryResult_t result;
	::SteamAPI_ISteamInventory_GenerateItems(::SteamInventory(), &result, items, quantities, 1);
}

void Steam::remove_item(this Steam& self, SteamItemInstanceID_t item) {
	SteamInventoryResult_t result;
	::SteamAPI_ISteamInventory_ConsumeItem(::SteamInventory(), &result, item, 1);
}

void Steam::transfer_item_quantity(this Steam& self, SteamItemInstanceID_t item1, u16 quantity, SteamItemInstanceID_t item2) {
	SteamInventoryResult_t result;
	::SteamAPI_ISteamInventory_TransferItemQuantity(::SteamInventory(), &result, item1, quantity, item2);
}