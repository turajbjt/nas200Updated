//public message
var msg_blank = "%s can not be blank.\n";
var msg_space = "Blanks or spaces are not allowed in %s.\n";
var msg_blank_in = "Blanks are not allowed in %s.\n";
var msg_invalid = "\nInvalid character or characters in %s.\nValid characters are: \n%s\n\n";
var msg_check_invalid = "%s contains an invalid number.";
var msg_greater = "%s must be greater than %s.";
var msg_less = "%s must be less than %s.";
var msg_first = "First";
var msg_second = "Second";
var msg_third = "Third";
var msg_fourth = "Fourth";

// backup
var msg_backup_job_name = "Job Name";

// shares
var msg_share_name = "Shared Folder Name";
var msg_share_folder =  "Folder name (specified folder)"
var noShare_msg = "No Shared Folder is selected. Please select a Shared Folder in the list.";
var noFolder_msg = "No Folder is associated with this Shared Folder.";
var noBrowse_msg = "Browsing requires Internet Explorer (V4 or later) on Windows.";
var noHD_msg = "No internal disk ready. Operation is disabled on shares.";
var dirError = "Directory must begin with '/'.";
var delshare_msg="Deleting Shared Folder: ";
var delshare_msg1="\nClick OK to confirm, Cancel to abort.";
var noSelectDisk_msg = "Please select one disk first."

// users
var deluser_msg = "Warning!\n\nDeleting this user will also delete their private folder,\nand all folders, files and data in the private folder." +
"\nTo retain this data, the Administrator must copy the files\nto another folder." +
"\n\nClick OK to confirm deletion, Cancel to abort.";
var noUser_msg = "No User selected. Please select a User in the list.";
var nameLong = "Length of the name is too long to fit the share feature. Action is canceled.";
var msg_username = "User name" ;
var msg_diskquota = "Disk quota";
var msg_pw_nomatch = "Password entries do not match, please enter again.\n";

// groups
var msg_group_name = "Group name";
var noGroup_msg = "No Group selected. Please select a Group in the list.";
var delGroup_msg = "Delete Group?\n";



//lan
var msg_ip_field = "%s field of IP Address";
var msg_mask_field = "%s field of Network Mask";
var msg_dhcp_start = "DHCP Server Start IP address";
var msg_dhcp_finish = "DHCP Server Finish IP address";
var msg_dhcp_greater = "\nDHCP Server finish address must be greater than start address";
//mac_addr
var msg_mac_addr = "Hardware (MAC) Address";
var msg_mac_default = "\nThis inserts the factory default value into the Hardware (MAC) address field.\nClick OK to continue or Cancel to retain the current value";
var msg_copy_from_pc = "\nThis copies the address of your PC into the Hardware (MAC) address field.\n- only required if your ISP has recorded the PC's hardware address.\n\nClick OK to continue or Cancel to retain the current value";
//menu
var msg_logout = "\nLogout?\n\nClick OK to logout or Cancel to continue";



function addstr(input_msg)
{
	var last_msg = "";
	var str_location;
	var temp_str_1 = "";
	var temp_str_2 = "";
	var str_num = 0;
	temp_str_1 = addstr.arguments[0];
	while(1)
	{
		str_location = temp_str_1.indexOf("%s");
		if(str_location >= 0)
		{
			str_num++;
			temp_str_2 = temp_str_1.substring(0,str_location);
			last_msg += temp_str_2 + addstr.arguments[str_num];
			temp_str_1 = temp_str_1.substring(str_location+2,temp_str_1.length);
			continue;
		}
		if(str_location < 0)
		{
			last_msg += temp_str_1;
			break;
		}
	}
	return last_msg;
}
