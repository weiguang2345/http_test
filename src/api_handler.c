#include "api_handler.h"
#include "parser.h"
#include "engine.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

static void handle_query(Storage* store,const char* body,char* response,int max_len){
	KvCommand cmd;
	if(parse_input(body,&cmd) != 0){
		snprintf(response,max_len,"{\"error\":\"Invalid query syntax\"}\n");
		return;
	}

	ExecutionResult result = engine_execute(store,&cmd);
	snprintf(response,max_len,"%s\n",result.message);
}

static void handle_health(Storage* store,const char* body,char* response,int max_len){
	(void)store;
	(void)body;
	snprintf(response,max_len,"{\"status\":\"ok\"}\n");
}

/*
 * 依次在以下位置查找静态文件：
 *   1. 环境变量 MINIKV_WEB_ROOT 指定的目录
 *   2. 当前目录的上一级目录下的 web/（在 build/ 目录中运行时）
 *   3. 当前目录下的 web/（在仓库根目录或发布包根目录中运行时）
 */
static FILE* open_web_file(const char* path,char* resolved,size_t resolved_len){
	const char* env_root = getenv("MINIKV_WEB_ROOT");
	char candidate[512];

	if(env_root && env_root[0]){
		snprintf(candidate,sizeof(candidate),"%s%s",env_root,path);
		FILE* file = fopen(candidate,"rb");
		if(file){
			snprintf(resolved,resolved_len,"%s",candidate);
			return file;
		}
	}

	const char* prefixes[] = {"..","."};
	for(size_t i = 0;i < sizeof(prefixes)/sizeof(prefixes[0]);i++){
		snprintf(candidate,sizeof(candidate),"%s/web%s",prefixes[i],path);
		FILE* file = fopen(candidate,"rb");
		if(file){
			snprintf(resolved,resolved_len,"%s",candidate);
			return file;
		}
	}

	return NULL;
}

static void handle_index(Storage* store,const char* body,char* response,int max_len){
	(void)store;
	(void)body;

	char filepath[512];
	FILE* file = open_web_file("/index.html",filepath,sizeof(filepath));
	if(!file){
		snprintf(response,max_len,"HTTP/1.0 404 Not Found\r\nContent-Type: application/json\r\n\r\n{\"error\":\"index.html not found\"}\n");
		return;
	}

	char file_content[8192];
	size_t bytes_read = fread(file_content,1,sizeof(file_content) - 1,file);
	file_content[bytes_read] = '\0';
	fclose(file);

	size_t header_len = (size_t)snprintf(response,max_len,
			"HTTP/1.0 200 OK\r\n"
			"Content-Type: text/html; charset=utf-8\r\n"
			"Content-Length: %zu\r\n"
			"\r\n",bytes_read);

	if(header_len + bytes_read >= (size_t)max_len){
		snprintf(response,max_len,"HTTP/1.0 500 Internal Server Error\r\nContent-Type: application/json\r\n\r\n{\"error\":\"index.html too large\"}\n");
		return;
	}

	memcpy(response + header_len,file_content,bytes_read);
	response[header_len + bytes_read] = '\0';
}

static void handle_static(Storage* store,const char* body,char* response,int max_len,const char* path){
	(void)store;
	(void)body;

	if(strstr(path,"..")){
		snprintf(response,max_len,"HTTP/1.0 400 Bad Request\r\nContent-Type: text/plain\r\nContent-Length: 11\r\n\r\nBad Request");
		return;
	}

	char filepath[512];
	FILE* file = open_web_file(path,filepath,sizeof(filepath));
	if(!file){
		snprintf(response,max_len,"HTTP/1.0 404 Not Found\r\nContent-Type: text/plain\r\nContent-Length: 14\r\n\r\nFile not found");
		return;
	}

	struct stat st;
	if(stat(filepath,&st) != 0 || st.st_size < 0){
		fclose(file);
		snprintf(response,max_len,"HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 14\r\n\r\nInternal error");
		return;
	}
	size_t file_size = (size_t)st.st_size;

	const char* content_type = "application/octet-stream";
	if(strstr(path,".css")){
		content_type = "text/css; charset=utf-8";
	} else if (strstr(path,".js")){
		content_type = "application/javascript; charset=utf-8";
	} else if (strstr(path,".html")){
		content_type = "text/html; charset=utf-8";
	} else if (strstr(path,".png")){
		content_type = "image/png";
	} else if (strstr(path,".jpg")){
		content_type = "image/jpeg";
	} else if (strstr(path,".svg")){
		content_type = "image/svg+xml";
	}

	char* file_content = malloc(file_size + 1);
	if(!file_content){
		fclose(file);
		snprintf(response,max_len,"HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 13\r\n\r\nOut of memory");
		return;
	}
	size_t bytes_read = fread(file_content,1,file_size,file);
	file_content[bytes_read] = '\0';
	fclose(file);
	file_size = bytes_read;

	size_t header_len = (size_t)snprintf(response,max_len,
			"HTTP/1.0 200 OK\r\n"
			"Content-Type: %s\r\n"
			"Content-Length: %zu\r\n"
			"\r\n",content_type,file_size);

	if(header_len + file_size >= (size_t)max_len){
		free(file_content);
		snprintf(response,max_len,"HTTP/1.0 500 Internal Server Error\r\nContent-Type: text/plain\r\nContent-Length: 14\r\n\r\nFile too large");
		return;
	}

	memcpy(response + header_len,file_content,file_size);
	response[header_len + file_size] = '\0';

	free(file_content);
}

typedef struct{
	const char* path;
	ApiHandlerFn handler;
}ApiRoute;

static ApiRoute routes[]={
	{"/api/query",handle_query},
	{"/api/health",handle_health},
	{"/",handle_index},
};

#define NUM_ROUTES (sizeof(routes)/sizeof(routes[0]))

void handle_api_request(Storage* store,const char* path,const char* body,char* response,int max_len){
	for(size_t i = 0;i < NUM_ROUTES;i++){
		if(strcmp(path,routes[i].path) == 0){
			routes[i].handler(store,body,response,max_len);
			return;
		}
	}

	handle_static(store,body,response,max_len,path);
}
