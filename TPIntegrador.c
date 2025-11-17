//  https://t.me/TPI_konig_bot
//  https://github.com/UnNombre86/TP-Integrador---Info-1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curl/curl.h>

typedef struct {
	char update_id[12];
	char user_id[12];
	char user_first_name[20];
	char date[12];
	char text[80];
} datos_t;

struct memory {
	char *response;
	size_t size;
};

static size_t cb(char *data, size_t size, size_t nmemb, void *clientp)
{
	size_t realsize = nmemb;
	struct memory *mem = clientp;

	char *ptr = realloc(mem->response, mem->size + realsize + 1);
	if(!ptr)
		return 0;  /* out of memory */

	mem->response = ptr;
	memcpy(&(mem->response[mem->size]), data, realsize);
	mem->size += realsize;
	mem->response[mem->size] = 0;

	return realsize;
}

void guardar_mensaje(char *mensaje)
{
	FILE *log = fopen("chat_history.log", "a");
	if(log == NULL)
	{
		printf("Error al abrir el log");
		exit(1);
	}

	fprintf(log, "%s", mensaje);
	fclose(log);
}

void reiniciar_datos(datos_t *reset)
{
	for(int i=0; i<12; i++)
	{
		reset->update_id[i]=0;
	}
	for(int i=0; i<12; i++)
	{
		reset->user_id[i]=0;
	}
	for(int i=0; i<20; i++)
	{
		reset->user_first_name[i]=0;
	}
	for(int i=0; i<12; i++)
	{
		reset->date[i]=0;
	}
	for(int i=0; i<80; i++)
	{
		reset->text[i]=0;
	}
}

void respuesta(datos_t datos, char *token)
{
	CURL *curl = curl_easy_init();

	char response_url[128] = "";
	if((strstr(datos.text, "chau")!=NULL)||(strstr(datos.text, "Chau")!=NULL))
	{
		snprintf(response_url, 128, "https://api.telegram.org/bot%s/sendMessage?chat_id=%s&text=Adios%%20%s!", token, datos.user_id, datos.user_first_name);

		char mensaje[80] = {0};
		snprintf(mensaje, 80, "Respuesta: Adios %s!\n", datos.user_first_name);
		guardar_mensaje(mensaje);
	}
	else{
		if((strstr(datos.text, "hola")!=NULL)||(strstr(datos.text, "Hola")!=NULL))
		{
			snprintf(response_url, 128, "https://api.telegram.org/bot%s/sendMessage?chat_id=%s&text=Hola%%20%s!", token, datos.user_id, datos.user_first_name);

			char mensaje[80] = {0};
			snprintf(mensaje, 80, "Respuesta: Hola %s!\n", datos.user_first_name);
			guardar_mensaje(mensaje);
		}
		else
			return;
	}	
	curl_easy_setopt(curl, CURLOPT_URL, response_url);
	struct memory chunk = {0};

	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);
	CURLcode res = curl_easy_perform(curl);
	if (res != CURLE_OK) {
		printf("Error al enviar mensaje: %s\n", curl_easy_strerror(res));
	}
}


int main(void)
{
	datos_t datos={0};

	for(;;)
	{
		sleep(2);
		FILE *token_file = fopen("/.conf/token.conf", "r");
		if (token_file == NULL) {
			printf("Error abriendo token.conf");
			exit(1);
		}

		char token [50];
		fscanf(token_file, " %s", token);
		fclose(token_file);
		char api_url[128] = "https://api.telegram.org/bot";
		snprintf(api_url, 128, "https://api.telegram.org/bot%s/getUpdates?offset=%s", token, datos.update_id);

		CURLcode res;
		CURL *curl = curl_easy_init();
		struct memory chunk = {0};

		if(curl) {
			curl_easy_setopt(curl, CURLOPT_URL, api_url);
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, cb);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&chunk);

			res = curl_easy_perform(curl);
			if (res != 0)
				printf("Error Código: %d\n", res);

			char *p = strstr(chunk.response, "update_id\":");
			if (!p) {
				continue;
			}

			reiniciar_datos(&datos);
			int j=0;
			for(char *i=(strstr(chunk.response, "update_id\":")+11);;i++)
			{
				if(*i==',')
					break;
				datos.update_id[j++] = *i;
			}
			printf("\n%s\n", datos.update_id);


			j=0;
			for(char *i=(strstr(chunk.response, "from\":{\"id\":")+12);;i++)
			{
				if(*i==',')
					break;
				datos.user_id[j++] = *i;
			}
			printf("%s\n", datos.user_id);


			j=0;
			for(char *i=(strstr(chunk.response, "first_name\":\"")+13);;i++)
			{
				if(*i=='"')
					break;
				datos.user_first_name[j++] = *i;
			}
			printf("%s\n", datos.user_first_name);


			j=0;
			for(char *i=(strstr(chunk.response, "date\":")+6);;i++)
			{
				if(*i==',')
					break;
				datos.date[j++] = *i;
			}
			printf("%s\n", datos.date);


			j=0;
			for(char *i=(strstr(chunk.response, "text\":\"")+7);;i++)
			{
				if(*i=='"')
					break;
				datos.text[j++] = *i;
			}
			printf("%s\n", datos.text);


			char mensaje[256] = {0};
			snprintf(mensaje, 256, "\n Hora: %s, Usuario: {ID: %s, Nombre %s}, texto: %s \n", datos.date, datos.user_id, datos.user_first_name, datos.text);
			guardar_mensaje(mensaje);

			respuesta(datos, token);

			free(chunk.response);
			curl_easy_cleanup(curl);
			sprintf(datos.update_id, "%d", (atoi(datos.update_id)+1));
		}
	}
}
