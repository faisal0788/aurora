FROM golang:1.26-alpine AS build
WORKDIR /src
COPY go.mod *.go room.html ./
RUN go test ./... && CGO_ENABLED=0 go build -trimpath -ldflags="-s -w" -o /aurora-online .

FROM scratch
COPY --from=build /aurora-online /aurora-online
COPY Go-LICENSE /Go-LICENSE
USER 65532:65532
EXPOSE 48113/udp
ENTRYPOINT ["/aurora-online", "serve"]
CMD ["--listen", "0.0.0.0:48113", "--rooms", "8"]
