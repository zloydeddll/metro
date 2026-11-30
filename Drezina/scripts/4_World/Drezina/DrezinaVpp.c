// VPPAdminTools: Drezina admins are the players with the permission Drezina:Admin (VPP → Permission Editor);
// MenuDrezinaMetro opens the «Metro» window of the admin panel. Both are registered with VPP's plugins.
class DrezinaVppAdmin
{
	static const string PERM_ADMIN = "Drezina:Admin";
	static const string PERM_WINDOW = "MenuDrezinaMetro";

	static bool IsAdmin(PlayerIdentity identity)
	{
		if (!identity || !GetPermissionManager())
			return false;
		return GetPermissionManager().VerifyPermission(identity.GetPlainId(), PERM_ADMIN, "", false);
	}
};

modded class ChatCommandManager
{
	override void OnInit()
	{
		super.OnInit();
		GetPermissionManager().AddPermissionType({DrezinaVppAdmin.PERM_ADMIN});
		GetPermissionManager().AddPermissionType({DrezinaVppAdmin.PERM_WINDOW});
	}
};
