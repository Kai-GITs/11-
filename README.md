# Module 11 - Deployment on Kubernetes

## Ringkasan

Repositori ini berisi hasil pengerjaan tutorial Kubernetes untuk Module 11 Advanced Programming. Seluruh bagian wajib dikerjakan di Minikube dengan Docker driver pada Windows. Bonus managed Kubernetes cluster tidak dikerjakan. Resource utama yang diuji adalah `hello-node` dan `spring-petclinic-rest`. Manifest final disiapkan agar bisa langsung di-apply ulang di cluster kosong.

## Setup Environment

Tool yang dipakai:

- Docker Desktop 29.4.2
- `kubectl` v1.34.1
- `minikube` v1.38.1

Perintah awal yang dipakai:

```powershell
minikube start --driver=docker
minikube dashboard --url
kubectl config view --minify
```

Potongan konfigurasi aktif:

```yaml
current-context: minikube
contexts:
- context:
    cluster: minikube
    namespace: default
    user: minikube
  name: minikube
```

Dashboard sempat berjalan melalui proxy lokal dengan URL:

```text
http://127.0.0.1:55730/api/v1/namespaces/kubernetes-dashboard/services/http:kubernetes-dashboard:/proxy/
```

## Hello Minikube

### Deployment `hello-node`

Deployment dibuat dengan image `registry.k8s.io/e2e-test-images/agnhost:2.39`:

```powershell
kubectl create deployment hello-node --image=registry.k8s.io/e2e-test-images/agnhost:2.39 -- /agnhost netexec --http-port=8080
kubectl get deployments
kubectl get pods
kubectl get events --sort-by=.metadata.creationTimestamp
kubectl logs -l app=hello-node
```

Hasil penting yang saya dapat:

```text
NAME         READY   UP-TO-DATE   AVAILABLE   AGE
hello-node   1/1     1            1           14s
```

```text
I0522 14:29:50.550559       1 log.go:195] Started HTTP server on port 8080
I0522 14:29:50.550833       1 log.go:195] Started UDP server on port  8081
```

### Service `hello-node`

Service diekspos sebagai `LoadBalancer`:

```powershell
kubectl expose deployment hello-node --type=LoadBalancer --port=8080
kubectl get services
```

Hasil service:

```text
NAME         TYPE           CLUSTER-IP      EXTERNAL-IP   PORT(S)          AGE
hello-node   LoadBalancer   10.105.149.85   <pending>     8080:32653/TCP   1s
```

Saat memakai proxy lokal untuk mengakses service, saya kirim tiga request HTTP dan ketiganya berhasil:

```text
200
200
200
```

Setelah request dikirim, log container bertambah:

```text
I0522 14:35:56.189261       1 log.go:195] GET /
I0522 14:35:56.213978       1 log.go:195] GET /
I0522 14:35:56.347735       1 log.go:195] GET /
```

### Metrics Server

Addon metrics server diaktifkan dengan:

```powershell
minikube addons enable metrics-server
kubectl get pods,services -n kube-system
kubectl top nodes
kubectl top pods
```

Pada percobaan pertama, `kubectl top` masih mengembalikan `Metrics API not available`. Setelah menunggu sekitar 45 detik, metrics mulai tersedia.

```text
NAME       CPU(cores)   CPU(%)   MEMORY(bytes)   MEMORY(%)
minikube   268m         1%       738Mi           4%
```

```text
NAME                          CPU(cores)   MEMORY(bytes)
hello-node-585ccb7764-ch9kf   1m           7Mi
```

## Refleksi Hello Minikube

### 1. Perbandingan log aplikasi sebelum dan sesudah service diakses

Sebelum service diakses, log `hello-node` hanya menampilkan pesan inisialisasi server HTTP dan UDP. Tidak ada request yang tercatat karena container baru saja hidup dan belum menerima trafik. Setelah service dibuka dan saya mengirim tiga request ke endpoint utama, log langsung bertambah dengan tiga baris `GET /`. Jumlah log memang meningkat setiap kali aplikasi dibuka atau dipanggil lagi. Ini menunjukkan bahwa request dari luar cluster berhasil diteruskan ke pod yang sama. Dari sini terlihat bahwa service berfungsi sebagai jalur akses ke pod, sedangkan catatan request tetap muncul di log aplikasi yang berjalan di dalam container.

### 2. Fungsi opsi `-n kube-system`

Opsi `-n` dipakai untuk memilih namespace yang menjadi target perintah `kubectl`. Saat saya menjalankan perintah tanpa opsi tersebut, `kubectl` memakai namespace aktif dari context, yaitu `default`. Karena deployment dan service yang saya buat berada di `default`, resource itu muncul pada output biasa. Resource milik komponen internal cluster seperti CoreDNS dan metrics server tidak muncul karena mereka berada di namespace `kube-system`. Setelah namespace diganti dengan `-n kube-system`, barulah pod dan service bawaan cluster terlihat. Jadi perbedaan output bukan karena resource hilang, melainkan karena Kubernetes memisahkan object ke dalam namespace yang berbeda.

## Rolling Update Deployment

### Deploy versi awal `3.0.2`

Deployment kedua dibuat dengan image `docker.io/springcommunity/spring-petclinic-rest:3.0.2`:

```powershell
kubectl create deployment spring-petclinic-rest --image=docker.io/springcommunity/spring-petclinic-rest:3.0.2
kubectl get deployments
kubectl get pods
kubectl logs deployment/spring-petclinic-rest
```

Potongan log yang paling penting:

```text
INFO  TomcatWebServer - Tomcat initialized with port(s): 9966 (http)
INFO  TomcatWebServer - Tomcat started on port(s): 9966 (http) with context path '/petclinic'
```

Service untuk aplikasi ini dibuat dengan:

```powershell
kubectl expose deployment spring-petclinic-rest --type=LoadBalancer --port=9966
```

Saat endpoint `/petclinic` diuji melalui proxy lokal, respons HTTP berhasil:

```text
200
```

### Scale ke 4 replica

Scaling dilakukan dengan:

```powershell
kubectl scale deployments/spring-petclinic-rest --replicas=4
kubectl get deployments
kubectl get rs
kubectl get pods -o wide
```

Hasil utamanya:

```text
NAME                    READY   UP-TO-DATE   AVAILABLE   AGE
spring-petclinic-rest   4/4     4            4           109s
```

```text
NAME                              DESIRED   CURRENT   READY   AGE
spring-petclinic-rest-69cbbd78b   4         4         4       109s
```

### Rolling update ke `3.2.1`

Sebelum update, image aktif pada deployment masih `3.0.2`. Setelah itu image diganti ke `3.2.1`:

```powershell
kubectl set image deployments/spring-petclinic-rest spring-petclinic-rest=docker.io/springcommunity/spring-petclinic-rest:3.2.1
kubectl rollout status deployments/spring-petclinic-rest
kubectl describe deployment/spring-petclinic-rest
```

Hasil penting dari `describe deployment`:

```text
Image:         docker.io/springcommunity/spring-petclinic-rest:3.2.1
OldReplicaSets:  spring-petclinic-rest-69cbbd78b (0/0 replicas created)
NewReplicaSet:   spring-petclinic-rest-695db76b69 (4/4 replicas created)
```

### Update gagal ke `4.0` dan rollback

Saya sengaja mengganti image ke tag yang tidak ada:

```powershell
kubectl set image deployments/spring-petclinic-rest spring-petclinic-rest=docker.io/springcommunity/spring-petclinic-rest:4.0
kubectl get deployments
kubectl get pods
kubectl rollout undo deployments/spring-petclinic-rest
kubectl rollout status deployments/spring-petclinic-rest
```

Saat image diarahkan ke `4.0`, deployment langsung turun ke kondisi tidak penuh sehat:

```text
NAME                    READY   UP-TO-DATE   AVAILABLE   AGE
spring-petclinic-rest   3/4     2            3           114m
```

Setelah `rollout undo`, deployment kembali ke image `3.2.1` dan sehat penuh:

```text
Image:         docker.io/springcommunity/spring-petclinic-rest:3.2.1
Replicas:      4 desired | 4 updated | 4 total | 4 available | 0 unavailable
```

## Manifest Kubernetes

Repositori ini menyimpan tiga file manifest:

- `deployment.yaml` untuk strategi `RollingUpdate`
- `service.yaml` untuk service `LoadBalancer` di port `9966`
- `deployment-recreate.yaml` untuk strategi `Recreate`

Manifest deployment saya tulis ulang secara manual agar bersih dari field runtime seperti `uid`, `resourceVersion`, `managedFields`, dan `status`. Saya juga menambahkan `startupProbe` dan `readinessProbe` TCP ke port `9966` supaya pod tidak dianggap siap terlalu cepat saat Spring Boot masih proses startup.

## Verifikasi Manifest di Cluster Kosong

Setelah manifest selesai, saya menghapus cluster lama lalu memulai ulang dari nol:

```powershell
minikube delete
minikube start --driver=docker
kubectl apply -f deployment.yaml
kubectl apply -f service.yaml
kubectl rollout status deployment/spring-petclinic-rest
kubectl get deployments
kubectl get pods
kubectl get services
```

Hasil verifikasi rolling update manifest:

```text
deployment "spring-petclinic-rest" successfully rolled out
```

```text
NAME                    READY   UP-TO-DATE   AVAILABLE   AGE
spring-petclinic-rest   4/4     4            4           32s
```

```text
NAME                    TYPE           CLUSTER-IP     EXTERNAL-IP   PORT(S)          AGE
spring-petclinic-rest   LoadBalancer   10.98.172.43   <pending>     9966:31386/TCP   33s
```

## Percobaan Recreate Strategy

Untuk menguji strategi `Recreate`, saya apply `deployment-recreate.yaml` ke deployment yang sama lalu memicu restart rollout:

```powershell
kubectl apply -f deployment-recreate.yaml
kubectl rollout restart deployment/spring-petclinic-rest
kubectl describe deployment/spring-petclinic-rest
```

Deployment terbaca memakai strategi `Recreate`:

```text
StrategyType:       Recreate
```

Event rollout menunjukkan ReplicaSet lama diturunkan ke nol lebih dulu, baru ReplicaSet baru dinaikkan:

```text
Scaled down replica set spring-petclinic-rest-64b857f686 from 4 to 0
Scaled up replica set spring-petclinic-rest-647bdc8c66 from 0 to 4
```

Perilaku ini cocok dengan definisi strategi `Recreate`, yaitu ada jeda ketika pod lama sudah hilang tetapi pod baru belum selesai naik.

## Refleksi Rolling Update dan Manifest

### 1. Perbedaan Rolling Update dan Recreate

Rolling Update mengganti pod lama secara bertahap sambil menjaga sebagian instance lama tetap hidup. Strategi ini cocok saat aplikasi perlu tetap tersedia selama proses update berjalan. Pada percobaan saya, Kubernetes membuat ReplicaSet baru untuk image `3.2.1` lalu menurunkan ReplicaSet `3.0.2` sedikit demi sedikit. Recreate bekerja dengan cara yang jauh lebih tegas karena semua pod lama dimatikan lebih dulu sebelum pod baru dibuat. Hasilnya lebih sederhana untuk beberapa kasus migrasi yang tidak aman dijalankan berdampingan, tetapi ada risiko downtime selama pod baru belum siap. Jadi perbedaan utamanya terletak pada trade-off antara kontinuitas layanan dan kesederhanaan proses pergantian versi.

### 2. Percobaan deploy dengan strategi Recreate

Saya menyiapkan file `deployment-recreate.yaml` yang memakai `strategy.type: Recreate`. Setelah file itu di-apply, saya memicu rollout restart agar Kubernetes benar-benar menjalankan strategi tersebut. Output `kubectl describe deployment` menunjukkan `StrategyType: Recreate`, jadi konfigurasi sudah terbaca dengan benar. Event deployment juga memperlihatkan ReplicaSet lama diturunkan dari 4 ke 0 terlebih dahulu, lalu ReplicaSet baru dinaikkan dari 0 ke 4. Perilaku ini berbeda dari rolling update yang mempertahankan sebagian pod lama selama transisi. Dari percobaan itu saya melihat bahwa recreate memang lebih mudah dipahami alurnya, tetapi risiko jeda layanan lebih tinggi karena tidak ada overlap antara versi lama dan versi baru.

### 3. Manfaat memakai manifest file Kubernetes

Manifest file membuat konfigurasi deployment bisa disimpan sebagai source of truth di repository. Saat saya menjalankan resource secara manual dengan `kubectl create` dan `kubectl expose`, langkah-langkahnya cepat, tetapi detail konfigurasi tersebar di riwayat terminal dan lebih mudah terlupa. Dengan manifest, saya bisa membuat ulang cluster kosong hanya dengan `kubectl apply -f deployment.yaml` dan `kubectl apply -f service.yaml`. Cara ini juga lebih aman untuk proses review karena isi konfigurasi terlihat jelas di file, termasuk replica count, image version, strategy, port, dan probe. Manifest memudahkan kolaborasi karena TA atau anggota tim lain bisa mengulang setup yang sama tanpa menebak command apa yang sebelumnya saya jalankan. Menurut saya, manfaat paling besar ada pada reproducibility, version control, dan kemudahan rollback konfigurasi.

### 4. Catatan saat update gagal dan rollback

Ketika image saya ganti ke tag `4.0`, deployment langsung tidak lagi berada pada kondisi sehat penuh. Nilai `AVAILABLE` turun menjadi `3/4`, yang menandakan update gagal mempertahankan jumlah instance siap yang diharapkan. Saya tidak membiarkan cluster terlalu lama berada pada kondisi tersebut karena tujuan utamanya adalah membuktikan bahwa image tidak valid akan merusak rollout. Setelah `kubectl rollout undo` dijalankan, deployment kembali memakai image `3.2.1` dan seluruh 4 replica kembali available. Dari sini terlihat bahwa revision history pada Deployment sangat berguna untuk pemulihan cepat. Mekanisme rollback ini membuat eksperimen update menjadi lebih aman karena kesalahan konfigurasi image tidak harus diselesaikan secara manual satu per satu pada setiap pod.

## Kesimpulan

Tutorial ini menunjukkan alur kerja Kubernetes dari level dasar sampai deployment strategy yang lebih realistis. Saya memakai Minikube untuk membuat cluster lokal, lalu memverifikasi deployment, service, scaling, metrics, rolling update, rollback, dan recreate strategy. Hasil akhir repository ini adalah dokumentasi refleksi dan manifest yang bisa langsung dipakai ulang. Fokus utama saya adalah memastikan file akhir tetap ringkas, bersih, dan cukup reproducible untuk diuji di mesin lain.
