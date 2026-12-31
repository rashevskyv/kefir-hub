#ifndef DEVOPTAB_SMB2_HPP
#define DEVOPTAB_SMB2_HPP

#ifdef BUILD_SMB2

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <sys/dirent.h>
#include <sys/iosupport.h>
#include <sys/param.h>
#include <unistd.h>

#include <mutex>
#include <vector>

#include <smb2/smb2.h>
#include <smb2/libsmb2.h>
#include <smb2/libsmb2-raw.h>

#include <switch.h>

class CSMB2FS{
public:
	// _url is "smb://server/share", the way a source is saved: the login is not part of it.
	CSMB2FS(std::string _url,std::string _username,std::string _password,std::string _name);
	~CSMB2FS();
	std::string name;

	// newlib wants "name:" here. without the colon it takes the default device, the sd card.
	int unregister_fs() const {
		return RemoveDevice((this->name + ":").c_str());
	}

	// AddDevice replaces a device of the same name.
	int register_fs() const {
		return AddDevice(&this->devoptab) < 0 ? -1 : 0;
	}

	static int       smb2fs_open     (struct _reent *r, void *fileStruct, const char *path, int flags, int mode);
	static int       smb2fs_close    (struct _reent *r, void *fd);
	static ssize_t   smb2fs_read     (struct _reent *r, void *fd, char *ptr, size_t len);
	static off_t     smb2fs_seek     (struct _reent *r, void *fd, off_t pos, int dir);
	static int       smb2fs_fstat    (struct _reent *r, void *fd, struct stat *st);
	static int       smb2fs_stat     (struct _reent *r, const char *file, struct stat *st);
	static DIR_ITER *smb2fs_diropen  (struct _reent *r, DIR_ITER *dirState, const char *path);
	static int       smb2fs_dirreset (struct _reent *r, DIR_ITER *dirState);
	static int       smb2fs_dirnext  (struct _reent *r, DIR_ITER *dirState, char *filename, struct stat *filestat);
	static int       smb2fs_dirclose (struct _reent *r, DIR_ITER *dirState);
	static int       smb2fs_statvfs  (struct _reent *r, const char *path, struct statvfs *buf);
	static int       smb2fs_lstat    (struct _reent *r, const char *file, struct stat *st);
	
	bool is_connected = false;
	
	uint32_t maxreadsize = 1024*1024;
	
	bool CheckConnection();
	bool RegisterFilesystem_v2();
	bool fs_regisered = false;
	std::string GetConnectUrl() const { return connect_url; }
	
	struct dircache{
		std::string name;
		std::string fullpathname;
		struct stat st;
	};
	
	std::vector<dircache> cachedirlist;
	
	private:
		std::string connect_url;

		int connect_v2();
		void disconnect();

		struct smb2_context * smb2 = nullptr;
		struct smb2_url *smb2url = nullptr;
		
		
		
		
		struct CSMB2FSFile {
				struct smb2fh *fh = nullptr;;
				smb2_stat_64  smb2st;
				off_t offset;
			};
	
			// newlib gives this memory raw: diropen sets both, dirclose frees the list.
			struct CSMB2FSDir {
				std::vector<dircache>* entries; // its own copy: two open folders must not share one
				size_t diridx;
			};
		
		
		std::string server = "";
		std::string username = "";
		std::string password = "";
		std::string path = "";



		std::mutex session_mutex;
		protected:
			devoptab_t devoptab = {};
		
	};

extern CSMB2FS* g_smb2fs;

#endif
#endif
