FROM node:20-alpine
WORKDIR /app
COPY unflatten.js server.js fetch.js ./
COPY pilot ./pilot
ENV PORT=3000
EXPOSE 3000
CMD ["node", "server.js"]